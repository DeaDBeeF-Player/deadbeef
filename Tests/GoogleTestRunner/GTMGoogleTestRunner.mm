//
//  GTMGoogleTestRunner.mm
//
//  Copyright 2013 Google Inc.
//
//  Licensed under the Apache License, Version 2.0 (the "License"); you may not
//  use this file except in compliance with the License.  You may obtain a copy
//  of the License at
//
//  http://www.apache.org/licenses/LICENSE-2.0
//
//  Unless required by applicable law or agreed to in writing, software
//  distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
//  WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
//  License for the specific language governing permissions and limitations under
//  the License.
//

#if !defined(__has_feature) || !__has_feature(objc_arc)
#error "This file requires ARC support."
#endif

// This is a XCTest based unit test that will run all of the GoogleTest
// https://code.google.com/p/googletest/
// based tests in the project, and will report results correctly via XCTest so
// that Xcode can pick them up in it's UI.

// XCTest dynamically creates one XCTest per GoogleTest.
// GoogleTest is set up using a custom event listener (GoogleTestPrinter)
// which knows how to log GoogleTest test results in a manner that XCTest (and
// the Xcode IDE) understand.

// Changed for DeaDBeeF: each GoogleTest suite gets an XCTestCase class of its
// own, and each test a method, so single suites and tests can be chosen in the
// same way as those of XCTest (xcodebuild -only-testing:Tests/Suite/test).
// The environment variable GTEST_FILTER is respected too, and a filter which
// matches nothing is a failure. The classes are made by +registerTestSuites,
// which has to be called when the test bundle was loaded, and before XCTest
// looks for tests: in the init method of the principal class of the bundle.

// This class is not compiled as part of the standard Google Toolbox For Mac
// project because of it's dependency on https://code.google.com/p/googletest/

// To use this:
// - Add GTMGoogleTestRunner to your test bundle sources.
// - Add gtest-all.cc from gtest to your test bundle sources.
// - Write some C++ tests and add them to your test bundle sources.
// - Call +[GTMGoogleTestRunner registerTestSuites], see above.
// - Build and run tests. Your C++ tests should just execute.

// NOTE:
// A key difference between how GTMGoogleTestRunner runs tests versus how a
// "standard" unit test package runs tests is that SetUpTestSuite/SetupTestCase
// and TeardownTestSuite/TeardownTestCase are going to be called before/after
// *every* individual test. Unfortunately this is due to restrictions in the
// design of GoogleTest in that the only way to run individual tests is to
// use a filter to focus on a specific test, and then "run" all the tests
// multiple times.
// If you have state that you need maintained across tests (not normally a
// great idea anyhow), using SetUp*, Teardown* is not going to work for you.
//
// Also note that if you are using Bazel/Tulsi that clicking on the tests in
// Xcode is not going to jump to the code. Unfortunately Bazel compiles relative
// paths into the tests, and Xcode requires full paths.

#import <XCTest/XCTest.h>
#import <objc/runtime.h>

#include <fnmatch.h>

#import "GTMGoogleTestRunner.h"
#include "gtest/gtest.h"

// This is a SPI for dealing with skipped tests.
@interface XCTSkippedTestContext : NSObject

- (instancetype)initWithExplanation:(NSString *)explanation
      evaluatedExpression:(NSString *)evaluatedExpression
                  message:(NSString *)message
        sourceCodeContext:(XCTSourceCodeContext *)sourceCodeContext;

@end

using ::testing::EmptyTestEventListener;
using ::testing::TestCase;
using ::testing::TestEventListener;
using ::testing::TestEventListeners;
using ::testing::TestInfo;
using ::testing::TestPartResult;
using ::testing::TestResult;
using ::testing::UnitTest;

@interface GTMGoogleTestRunner ()

// We need Xcode 11.4 or better to support test skipping.
#define IS_XCODE_11_4_OR_BETTER                 \
  (__IPHONE_OS_VERSION_MAX_ALLOWED >= 130400 || \
   __MAC_OS_X_VERSION_MAX_ALLOWED >= 101504)

// We need Xcode 11.4 or better to support XCTIssue.
#define IS_XCODE_12_0_OR_BETTER                 \
  (__IPHONE_OS_VERSION_MAX_ALLOWED >= 130700 || \
   __MAC_OS_X_VERSION_MAX_ALLOWED >= 101504)

#if IS_XCODE_11_4_OR_BETTER

// If a test has been skipped this will be set with an exception describing
// the skipped test.
@property(nonatomic) _XCTSkipFailureException *skipException;
#endif

@end

namespace {

// A gtest printer that takes care of reporting gtest results via the
// XCTest interface. Note that a test suite in XCTest == a test case in gtest
// and a test case in XCTest == a test in gtest.
// This will handle fatal and non-fatal gtests properly.
class GoogleTestPrinter : public EmptyTestEventListener {
 public:
  GoogleTestPrinter(GTMGoogleTestRunner *test_case) : test_case_(test_case) {}

  virtual ~GoogleTestPrinter() {}

  virtual void OnTestPartResult(const TestPartResult &test_part_result) {
    if (test_part_result.passed()) {
      return;
    }

    const char *file_name = test_part_result.file_name();
    NSString *file = @(file_name ? file_name : "<file name unavailable>");
    int line = test_part_result.line_number();
    NSString *summary = @(test_part_result.summary());

    // gtest likes to give multi-line summaries. These don't look good in
    // the Xcode UI, so we clean them up.
    NSString *oneLineSummary =
        [summary stringByReplacingOccurrencesOfString:@"\n" withString:@" "];
    BOOL expected = test_part_result.nonfatally_failed();
#if IS_XCODE_11_4_OR_BETTER
    XCTSourceCodeLocation *location =
        [[XCTSourceCodeLocation alloc] initWithFilePath:file lineNumber:line];
    XCTSourceCodeContext *codeContext =
        [[XCTSourceCodeContext alloc] initWithLocation:location];

    if (test_part_result.skipped()) {
      // Test skipping works differently than other test failures in XCTest in
      // that it is done via exceptions. We can't throw the exception from
      // here though because it will be caught by the GUnit test
      // infrastructure and reported as an error. So we record all of the data
      // we need, and then throw the exception in -runGoogleTest once we are
      // above the GUnit exception handling code.
      XCTSkippedTestContext *skippedContext =
          [[XCTSkippedTestContext alloc] initWithExplanation:oneLineSummary
                                         evaluatedExpression:nil
                                                     message:nil
                                           sourceCodeContext:codeContext];
      NSDictionary *userInfo =
          @{@"XCTestErrorUserInfoKeySkippedTestContext" : skippedContext};
      test_case_.skipException = [[_XCTSkipFailureException alloc]
          initWithName:@"_XCTSkipFailureException"
                reason:@"Test skipped"
              userInfo:userInfo];
      return;
    } else {
#if IS_XCODE_12_0_OR_BETTER
      XCTIssue *issue = [[XCTIssue alloc]
                 initWithType:expected ? XCTIssueTypeAssertionFailure
                                       : XCTIssueTypeUncaughtException
           compactDescription:oneLineSummary
          detailedDescription:summary
            sourceCodeContext:codeContext
              associatedError:nil
                  attachments:@[]];
      [test_case_ recordIssue:issue];
      return;
#endif  // IS_XCODE_12_0_OR_BETTER
    }

#else  // IS_XCODE_11_4_OR_BETTER
    [test_case_ recordFailureWithDescription:oneLineSummary
                                      inFile:file
                                      atLine:line
                                    expected:expected];
#endif
  }

 private:
  GTMGoogleTestRunner *test_case_;
};

// The names of the classes and methods for GoogleTest names. Those of tests with
// parameters have slashes, which separate the class and the method in XCTest.
NSString *IdentifierFromGTestName(const char *name) {
  return [@(name) stringByReplacingOccurrencesOfString:@"/" withString:@"_"];
}

// Whether the name matches one of the patterns, which are separated by colons.
BOOL MatchesPatterns(NSString *patterns, NSString *name) {
  for (NSString *pattern in [patterns componentsSeparatedByString:@":"]) {
    if (fnmatch(pattern.UTF8String, name.UTF8String, 0) == 0) {
      return YES;
    }
  }
  return NO;
}

// Whether a filter of GoogleTest ("positive:patterns-negative:patterns") lets
// the test run. GoogleTest has no public function for that.
BOOL MatchesFilter(NSString *filter, NSString *name) {
  NSRange dash = [filter rangeOfString:@"-"];
  if (dash.location == NSNotFound) {
    return MatchesPatterns(filter, name);
  }
  NSString *positive = [filter substringToIndex:dash.location];
  NSString *negative = [filter substringFromIndex:dash.location + 1];
  return (positive.length == 0 || MatchesPatterns(positive, name)) &&
         !MatchesPatterns(negative, name);
}

// The GoogleTest names ("Suite.Test") of the methods of each class, both by
// their names. The methods are in the order of the tests.
NSMutableDictionary<NSString *, NSMutableDictionary<NSString *, NSString *> *> *gTestNames;
NSMutableDictionary<NSString *, NSMutableArray<NSString *> *> *gMethods;

}  // namespace


@implementation GTMGoogleTestRunner

+ (void)initGoogleTest {
  static dispatch_once_t onceToken;
  dispatch_once(&onceToken, ^{
    NSArray *arguments = [NSProcessInfo processInfo].arguments;
    int argc = (int)arguments.count;
    char **argv = static_cast<char **>(alloca((sizeof(char *) * (argc + 1))));
    for (int index = 0; index < argc; index++) {
      argv[index] = const_cast<char *>([arguments[index] UTF8String]);
    }
    argv[argc] = NULL;

    testing::InitGoogleTest(&argc, argv);
  });
}

+ (void)registerTestSuites {
  [GTMGoogleTestRunner initGoogleTest];
  gTestNames = [NSMutableDictionary new];
  gMethods = [NSMutableDictionary new];
  NSString *filter = @(GTEST_FLAG_GET(filter).c_str());
  Method method = class_getInstanceMethod(self, @selector(runGoogleTest));
  IMP implementation = method_getImplementation(method);
  const char *encoding = method_getTypeEncoding(method);

  UnitTest *test = UnitTest::GetInstance();
  int total_test_case_count = test->total_test_case_count();
  for (int i = 0; i < total_test_case_count; ++i) {
    const TestCase *test_case = test->GetTestCase(i);
    NSString *className = IdentifierFromGTestName(test_case->name());
    Class cls = Nil;
    int total_test_count = test_case->total_test_count();
    for (int j = 0; j < total_test_count; ++j) {
      const TestInfo *test_info = test_case->GetTestInfo(j);
      NSString *testName = [NSString
          stringWithFormat:@"%s.%s", test_case->name(), test_info->name()];
      if (!MatchesFilter(filter, testName)) {
        continue;
      }
      if (cls == Nil) {
        cls = objc_allocateClassPair(self, className.UTF8String, 0);
        if (cls == Nil) {
          [NSException raise:NSInternalInconsistencyException
                      format:@"There is another class with the name of the "
                             @"test suite %s.", test_case->name()];
        }
        gTestNames[className] = [NSMutableDictionary new];
        gMethods[className] = [NSMutableArray new];
      }
      NSString *methodName = IdentifierFromGTestName(test_info->name());
      if (!class_addMethod(cls, NSSelectorFromString(methodName),
                           implementation, encoding)) {
        [NSException raise:NSInternalInconsistencyException
                    format:@"Unable to add %@ to %@.", methodName, className];
      }
      gTestNames[className][methodName] = testName;
      [gMethods[className] addObject:methodName];
    }
    if (cls != Nil) {
      objc_registerClassPair(cls);
    }
  }
}

// The methods of GoogleTest suites don't need to start with "test".
+ (NSArray<NSInvocation *> *)testInvocations {
  NSMutableArray<NSInvocation *> *invocations = [NSMutableArray new];
  NSArray<NSString *> *methods = gMethods[NSStringFromClass(self)];
  if (self == [GTMGoogleTestRunner class] && gMethods.count == 0) {
    methods = @[ NSStringFromSelector(@selector(noTestMatchesTheFilter)) ];
  }
  for (NSString *name in methods) {
    SEL selector = NSSelectorFromString(name);
    NSInvocation *invocation = [NSInvocation
        invocationWithMethodSignature:
            [self instanceMethodSignatureForSelector:selector]];
    invocation.selector = selector;
    [invocations addObject:invocation];
  }
  return invocations;
}

- (void)noTestMatchesTheFilter {
  XCTFail(@"No GoogleTest matches the filter, or +registerTestSuites wasn't "
          @"called.");
}

- (void)runGoogleTest {
  NSString *testName = gTestNames[NSStringFromClass([self class])]
                                 [NSStringFromSelector(self.invocation.selector)];

  // Gets hold of the event listener list.
  TestEventListeners &listeners = UnitTest::GetInstance()->listeners();

  // Adds a listener to the end.
  GoogleTestPrinter printer = GoogleTestPrinter(self);
  listeners.Append(&printer);

  // Remove the default printer if it exists.
  TestEventListener *defaultListener = listeners.default_result_printer();
  if (defaultListener) {
    delete listeners.Release(defaultListener);
  }

  // Since there is no way of running a single GoogleTest directly, we use the
  // filter mechanism in GoogleTest to simulate it for us.
  GTEST_FLAG_SET(filter, testName.UTF8String);

  // Intentionally ignore return value of RUN_ALL_TESTS. We will be printing
  // the output appropriately, and there is no reason to mark this test as
  // "failed" if RUN_ALL_TESTS returns non-zero.
  (void)RUN_ALL_TESTS();

  // Remove the listener that we added.
  listeners.Release(&printer);

  // If there was a test skip, skipException will be set.
  NSException *exception = self.skipException;
  if (exception) {
    self.skipException = nil;
    @throw exception;
  }
}

@end
