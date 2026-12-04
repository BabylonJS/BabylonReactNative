#include "NativeSmokeTests.h"
#include "NativeArchiveProbe.h"

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <exception>
#include <future>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <typeinfo>

#if defined(ANDROID)
#include <android/log.h>
#endif

namespace NativeTests
{
    namespace
    {
        using namespace std::chrono_literals;
        using namespace facebook;

        void Log(const std::string& message)
        {
#if defined(ANDROID)
            __android_log_write(ANDROID_LOG_INFO, "BRNNativeTests", message.c_str());
#else
            std::cout << message << std::endl;
#endif
        }

        void Require(bool condition, const char* message)
        {
            if (!condition)
            {
                throw std::runtime_error{message};
            }
        }

        void CheckRttiAndExceptions()
        {
            bool caught{};
            // These exceptions originate in libc++, not in the host or our probe.
            try
            {
                (void)std::stoi("not a number");
            }
            catch (const std::invalid_argument&)
            {
                caught = true;
            }
            Require(caught, "Host did not catch libc++ std::invalid_argument");

            caught = false;
            try
            {
                (void)std::stoi("999999999999999999999999999999999999999");
            }
            catch (const std::out_of_range&)
            {
                caught = true;
            }
            Require(caught, "Host did not catch libc++ std::out_of_range");

            caught = false;
            try
            {
                (void)std::stoi("not a number");
            }
            catch (const std::exception&)
            {
                caught = true;
            }
            Require(caught, "Host did not catch libc++ through std::exception");

            caught = false;
            try
            {
                ThrowNativeException();
            }
            catch (const std::invalid_argument&)
            {
                caught = true;
            }
            Require(caught, "Host did not catch the native archive's std::invalid_argument");

            const auto object = MakeNativeObject();
            const auto* base = object.get();
            Require(dynamic_cast<const Derived*>(base) != nullptr, "Cross-archive dynamic_cast failed");
            Require(typeid(*base) == typeid(Derived), "Cross-archive type_info mismatch");
        }

        void Evaluate(jsi::Runtime& runtime, const char* script)
        {
            runtime.evaluateJavaScript(std::make_shared<jsi::StringBuffer>(script), "NativeSmokeTests.js");
        }

        class Watchdog
        {
        public:
            Watchdog() : m_thread{[this]()
            {
                std::unique_lock lock{m_mutex};
                if (!m_condition.wait_for(lock, 120s, [this]() { return m_finished; }))
                {
                    Log("FAIL: Native tests deadlocked (possible #773); terminating host");
                    std::_Exit(EXIT_FAILURE);
                }
            }}
            {
            }

            ~Watchdog()
            {
                {
                    std::lock_guard lock{m_mutex};
                    m_finished = true;
                }
                m_condition.notify_one();
                m_thread.join();
            }

        private:
            std::mutex m_mutex;
            std::condition_variable m_condition;
            bool m_finished{};
            std::thread m_thread;
        };

        class JavaScriptThread
        {
        public:
            explicit JavaScriptThread(RuntimeFactory makeRuntime)
                : m_thread{[this, makeRuntime]()
                {
                    try
                    {
                        auto runtime = makeRuntime();
                        struct Cleanup
                        {
                            ~Cleanup() { BabylonNative::Deinitialize(); }
                        } cleanup;

                        CheckRttiAndExceptions();
                        Log("PASS: cross-archive RTTI and libc++ exception matching");
                        Initialize(*runtime);
                        const auto module = runtime->global().getPropertyAsObject(*runtime, "BabylonNative");
                        Require(module.isHostObject(*runtime), "BRN did not install its JSI host object");
                        Require(module.getHostObject<jsi::HostObject>(*runtime) != nullptr, "JSI host-object RTTI failed");

                        Initialize(*runtime);
                        Require(jsi::Object::strictEquals(*runtime, module, runtime->global().getPropertyAsObject(*runtime, "BabylonNative")),
                            "Repeated initialization replaced the BRN module");
                        Log("PASS: BRN initialization and JSI host object");
                        m_initialized.set_value();

                        for (;;)
                        {
                            std::function<void(jsi::Runtime&)> callback;
                            {
                                std::unique_lock lock{m_mutex};
                                m_condition.wait(lock, [this]() { return m_stopping || !m_callbacks.empty(); });
                                if (m_stopping)
                                {
                                    break;
                                }
                                callback = std::move(m_callbacks.front());
                                m_callbacks.pop_front();
                            }
                            callback(*runtime);
                            runtime->drainMicrotasks();
                        }
                    }
                    catch (...)
                    {
                        // Transfer worker failures to the test host; never report success after an exception.
                        std::lock_guard lock{m_mutex};
                        m_error = std::current_exception();
                        m_stopping = true;
                    }
                }}
            {
            }

            ~JavaScriptThread()
            {
                {
                    std::lock_guard lock{m_mutex};
                    m_stopping = true;
                }
                m_condition.notify_one();
                m_thread.join();
            }

            void WaitForInitialization()
            {
                auto initialized = m_initialized.get_future();
                const auto deadline = std::chrono::steady_clock::now() + 30s;
                while (initialized.wait_for(10ms) != std::future_status::ready)
                {
                    CheckError();
                    Require(std::chrono::steady_clock::now() < deadline, "BRN initialization timed out");
                }
                initialized.get();
                CheckError();
            }

            void Dispatch(std::function<void(jsi::Runtime&)> callback)
            {
                {
                    std::lock_guard lock{m_mutex};
                    m_callbacks.emplace_back(std::move(callback));
                }
                m_condition.notify_one();
            }

            void CheckError()
            {
                std::lock_guard lock{m_mutex};
                if (m_error)
                {
                    std::rethrow_exception(m_error);
                }
            }

            void Initialize(jsi::Runtime& runtime)
            {
                BabylonNative::Initialize(runtime, [this](std::function<void()> callback)
                {
                    Dispatch([callback = std::move(callback)](jsi::Runtime&) { callback(); });
                });
            }

        private:
            std::mutex m_mutex;
            std::condition_variable m_condition;
            std::deque<std::function<void(jsi::Runtime&)>> m_callbacks;
            std::promise<void> m_initialized;
            std::exception_ptr m_error;
            bool m_stopping{};
            std::thread m_thread;
        };
    }

    void Run(BabylonNative::WindowType window, RuntimeFactory makeRuntime, const std::string& engineScript)
    {
        Watchdog watchdog;
        std::promise<void> rendered;
        auto completed = rendered.get_future();
        std::mutex viewMutex;
        std::deque<std::function<void()>> viewCallbacks;
        JavaScriptThread javascript{makeRuntime};
        javascript.WaitForInitialization();
        BabylonNative::UpdateView(window, 64, 64);

        javascript.Dispatch([&](jsi::Runtime& runtime)
        {
            auto callbackIndex = std::make_shared<unsigned int>(0);
            auto install = [&](const char* name, unsigned int argumentCount, jsi::HostFunctionType callback)
            {
                runtime.global().setProperty(runtime, name,
                    jsi::Function::createFromHostFunction(runtime, jsi::PropNameID::forAscii(runtime, name), argumentCount, std::move(callback)));
            };
            install("nativeSmokeInitialize", 1, [&, callbackIndex](jsi::Runtime& rt, const jsi::Value&, const jsi::Value* args, size_t count)
            {
                Require(count == 1, "initialize requires a completion callback");
                const auto name = "nativeSmokeInitialize" + std::to_string((*callbackIndex)++);
                rt.global().setProperty(rt, name.c_str(), args[0]);
                javascript.Dispatch([&javascript, name](jsi::Runtime& rt)
                {
                    javascript.Initialize(rt);
                    rt.global().getPropertyAsFunction(rt, name.c_str()).call(rt);
                    rt.global().setProperty(rt, name.c_str(), jsi::Value::undefined());
                });
                return jsi::Value::undefined();
            });
            install("nativeSmokeMountView", 0, [&](jsi::Runtime&, const jsi::Value&, const jsi::Value*, size_t)
            {
                std::lock_guard lock{viewMutex};
                viewCallbacks.emplace_back([window]() { BabylonNative::UpdateView(window, 64, 64); });
                return jsi::Value::undefined();
            });
            install("nativeSmokeResetView", 1, [&, callbackIndex](jsi::Runtime& rt, const jsi::Value&, const jsi::Value* args, size_t count)
            {
                Require(count == 1, "resetView requires a completion callback");
                const auto name = "nativeSmokeReset" + std::to_string((*callbackIndex)++);
                rt.global().setProperty(rt, name.c_str(), args[0]);
                // A bridge call is asynchronous independently of the next native view mount.
                javascript.Dispatch([&javascript, &viewMutex, &viewCallbacks, name](jsi::Runtime&)
                {
                    std::lock_guard lock{viewMutex};
                    viewCallbacks.emplace_back([&javascript, name]()
                    {
                        BabylonNative::ResetView();
                        javascript.Dispatch([name](jsi::Runtime& rt)
                        {
                            rt.global().getPropertyAsFunction(rt, name.c_str()).call(rt);
                            rt.global().setProperty(rt, name.c_str(), jsi::Value::undefined());
                        });
                    });
                });
                return jsi::Value::undefined();
            });
            install("nativeSmokeLog", 1, [](jsi::Runtime& rt, const jsi::Value&, const jsi::Value* args, size_t count)
            {
                Require(count == 1, "nativeSmokeLog requires a message");
                Log(args[0].asString(rt).utf8(rt));
                return jsi::Value::undefined();
            });
            install("failNativeSmokeTest", 1, [&rendered](jsi::Runtime& rt, const jsi::Value&, const jsi::Value* args, size_t count)
            {
                Require(count == 1, "failNativeSmokeTest requires an error");
                rendered.set_exception(std::make_exception_ptr(std::runtime_error{args[0].asString(rt).utf8(rt)}));
                return jsi::Value::undefined();
            });
            runtime.global().setProperty(runtime, "completeNativeSmokeTest",
                jsi::Function::createFromHostFunction(runtime, jsi::PropNameID::forAscii(runtime, "completeNativeSmokeTest"), 0,
                    [&rendered](jsi::Runtime&, const jsi::Value&, const jsi::Value*, size_t)
                    {
                        rendered.set_value();
                        return jsi::Value::undefined();
                    }));
            Evaluate(runtime, R"(
                globalThis.global = globalThis;
                globalThis.nativeCallSyncHook = function() {};
                globalThis.setImmediate = (callback, ...args) => setTimeout(() => callback(...args), 0);
                globalThis.clearImmediate = clearTimeout;
                globalThis.console = {
                    log: (...args) => nativeSmokeLog(args.join(" ")),
                    warn: (...args) => nativeSmokeLog(args.join(" ")),
                    error: (...args) => nativeSmokeLog(args.join(" ")),
                };
            )");
            runtime.evaluateJavaScript(std::make_shared<jsi::StringBuffer>(engineScript), "engine.js");
        });

        const auto deadline = std::chrono::steady_clock::now() + 90s;
        while (completed.wait_for(0ms) != std::future_status::ready)
        {
            javascript.CheckError();
            Require(std::chrono::steady_clock::now() < deadline, "Engine recreation timed out (possible #773 deadlock)");
            std::deque<std::function<void()>> callbacks;
            {
                std::lock_guard lock{viewMutex};
                callbacks.swap(viewCallbacks);
            }
            for (const auto& callback : callbacks)
            {
                callback();
            }
            BabylonNative::RenderView();
            std::this_thread::sleep_for(1ms);
        }
        completed.get();
        javascript.CheckError();
        BabylonNative::ResetView();
    }
}
