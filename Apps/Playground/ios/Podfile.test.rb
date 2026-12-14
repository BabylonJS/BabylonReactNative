require 'minitest/autorun'
require 'ostruct'

class PlaygroundPodfileTest < Minitest::Test
  class PodfileContext
    attr_reader :options

    def require_relative(_path); end
    def platform(*_args); end
    def workspace(*_args); end
    def setup_permissions(*_args); end

    def use_test_app!(options = {})
      @options = options
    end
  end

  def apply_post_install(targets)
    context = PodfileContext.new
    context.instance_eval(File.read(File.join(__dir__, 'Podfile')), 'Podfile')
    installer = OpenStruct.new(pods_project: OpenStruct.new(targets: targets))
    context.options.fetch(:post_install).call(installer)
  end

  def target(name, settings)
    OpenStruct.new(
      name: name,
      build_configurations: settings.map { |value| OpenStruct.new(build_settings: value) }
    )
  end

  def test_raises_old_and_missing_deployment_targets_in_all_configurations
    settings = [
      { 'IPHONEOS_DEPLOYMENT_TARGET' => '12.4' },
      {}
    ]
    apply_post_install([target('RNPermissions-RNPermissionsPrivacyInfo', settings)])

    settings.each do |config|
      assert_equal '16.0', config['IPHONEOS_DEPLOYMENT_TARGET']
    end
  end

  def test_preserves_higher_deployment_targets_and_other_cpp_settings
    settings = {
      'IPHONEOS_DEPLOYMENT_TARGET' => '17.0',
      'CLANG_CXX_LANGUAGE_STANDARD' => 'c++20'
    }
    apply_post_install([target('React-Core', [settings])])

    assert_equal '17.0', settings['IPHONEOS_DEPLOYMENT_TARGET']
    assert_equal 'c++20', settings['CLANG_CXX_LANGUAGE_STANDARD']
  end

  def test_builds_only_fmt_as_cpp17
    fmt_settings = [
      { 'CLANG_CXX_LANGUAGE_STANDARD' => 'c++20' },
      { 'CLANG_CXX_LANGUAGE_STANDARD' => 'c++20' }
    ]
    other_settings = {}
    apply_post_install([
      target('fmt', fmt_settings),
      target('OtherPod', [other_settings])
    ])

    fmt_settings.each do |config|
      assert_equal 'c++17', config['CLANG_CXX_LANGUAGE_STANDARD']
    end
    refute other_settings.key?('CLANG_CXX_LANGUAGE_STANDARD')
  end
end
