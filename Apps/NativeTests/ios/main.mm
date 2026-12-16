#import <UIKit/UIKit.h>

#include "NativeSmokeTests.h"

@interface NativeSmokeTestsDelegate : UIResponder <UIApplicationDelegate>
@end

@implementation NativeSmokeTestsDelegate
- (BOOL)application:(UIApplication *)application
    didFinishLaunchingWithOptions:(NSDictionary *)options {
  return YES;
}
@end

@interface NativeSmokeTestsSceneDelegate : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow *window;
@end

@implementation NativeSmokeTestsSceneDelegate
- (void)scene:(UIScene *)scene
    willConnectToSession:(UISceneSession *)session
                 options:(UISceneConnectionOptions *)connectionOptions {
  if (![scene isKindOfClass:UIWindowScene.class]) {
    return;
  }
  self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
  self.window.rootViewController = [UIViewController new];
  [self.window makeKeyAndVisible];

  dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
    NSString *result;
    if (const char *failure = NativeTests::Run()) {
      result = [NSString stringWithFormat:@"FAIL: %s\n", failure];
    } else {
      result = @"PASS: native smoke and TextDecoder registration checks\n";
    }
    NSLog(@"%@", result);
    auto documents = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory,
                                                         NSUserDomainMask, YES)
                         .firstObject;
    NSError *error = nil;
    if (![result writeToFile:[documents stringByAppendingPathComponent:
                                            @"native-smoke-tests.txt"]
                  atomically:YES
                    encoding:NSUTF8StringEncoding
                       error:&error]) {
      NSLog(@"Failed to write native smoke test result: %@", error);
      abort();
    }
  });
}
@end

int main(int argc, char *argv[]) {
  @autoreleasepool {
    return UIApplicationMain(argc, argv, nil,
                             NSStringFromClass(NativeSmokeTestsDelegate.class));
  }
}
