#import <MetalKit/MetalKit.h>
#import <UIKit/UIKit.h>

#include "NativeSmokeTests.h"
#include <JSCRuntime.h>

#include <exception>
#include <stdexcept>

@interface NativeSmokeTestsDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow* window;
@end

@implementation NativeSmokeTestsDelegate
- (BOOL)application:(UIApplication*)application didFinishLaunchingWithOptions:(NSDictionary*)options
{
    self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    auto controller = [UIViewController new];
    auto view = [[MTKView alloc] initWithFrame:CGRectMake(0, 0, 64, 64) device:MTLCreateSystemDefaultDevice()];
    view.paused = YES;
    view.enableSetNeedsDisplay = NO;
    controller.view = view;
    self.window.rootViewController = controller;
    [self.window makeKeyAndVisible];

    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        NSString* result;
        try
        {
            NSError* readError = nil;
            auto source = [NSString stringWithContentsOfFile:[NSBundle.mainBundle pathForResource:@"engine" ofType:@"js"]
                                                   encoding:NSUTF8StringEncoding error:&readError];
            if (!source)
            {
                throw std::runtime_error{"Failed to read engine.js from the test bundle"};
            }
            NativeTests::Run(view, facebook::jsc::makeJSCRuntime, source.UTF8String);
            result = @"PASS: RTTI, libc++ exceptions, BRN initialization, engine recreation\n";
        }
        catch (const std::exception& error)
        {
            result = [NSString stringWithFormat:@"FAIL: %s\n", error.what()];
        }
        NSLog(@"%@", result);
        auto documents = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
        NSError* error = nil;
        if (![result writeToFile:[documents stringByAppendingPathComponent:@"native-smoke-tests.txt"]
                     atomically:YES encoding:NSUTF8StringEncoding error:&error])
        {
            NSLog(@"Failed to write native smoke test result: %@", error);
            abort();
        }
    });
    return YES;
}
@end

int main(int argc, char* argv[])
{
    @autoreleasepool
    {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(NativeSmokeTestsDelegate.class));
    }
}
