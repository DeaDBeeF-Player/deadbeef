/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#import <Cocoa/Cocoa.h>
#import <XCTest/XCTest.h>
#import <objc/runtime.h>
#import "CommandLineFiles.h"

@interface CommandLineFilesTestsDelegate : NSObject <NSApplicationDelegate>
@property (nonatomic) NSMutableArray<NSString *> *openedFiles;
@end

@implementation CommandLineFilesTestsDelegate

- (void)application:(NSApplication *)sender openFiles:(NSArray<NSString *> *)filenames {
    [self.openedFiles addObjectsFromArray:filenames];
}

@end

/// Tests which files AppKit opens when an application is launched with a file on the command line. The test process takes
/// the place of the application: only its arguments are replaced, and AppKit reads them in finishLaunching.
/// The defaults are changed only in memory.
@interface CommandLineFilesTests : XCTestCase

@property (nonatomic) CommandLineFilesTestsDelegate *delegate;
@property (nonatomic) id<NSApplicationDelegate> savedDelegate;
@property (nonatomic) NSDictionary<NSString *, id> *savedArgumentDefaults;
@property (nonatomic) NSDictionary<NSString *, id> *savedRegisteredDefaults;
@property (nonatomic) Method argumentsMethod;
@property (nonatomic) IMP savedArguments;
@property (nonatomic) IMP testArguments;

@end

@implementation CommandLineFilesTests

- (void)setUp {
    // Xcode can give the default to the processes it starts, as an argument
    NSUserDefaults *defaults = NSUserDefaults.standardUserDefaults;
    self.savedArgumentDefaults = [defaults volatileDomainForName:NSArgumentDomain];
    self.savedRegisteredDefaults = [defaults volatileDomainForName:NSRegistrationDomain];
    [defaults setVolatileDomain:@{} forName:NSArgumentDomain];

    self.testArguments = imp_implementationWithBlock(^NSArray<NSString *> *(NSProcessInfo *info) {
        return @[ @"/program", @"/etc/hosts" ];
    });
    self.argumentsMethod = class_getInstanceMethod(object_getClass(NSProcessInfo.processInfo), @selector(arguments));
    self.savedArguments = method_setImplementation(self.argumentsMethod, self.testArguments);

    NSApplication *app = NSApplication.sharedApplication;
    self.savedDelegate = app.delegate;
    self.delegate = [CommandLineFilesTestsDelegate new];
    self.delegate.openedFiles = [NSMutableArray new];
    app.delegate = self.delegate;
}

- (void)tearDown {
    NSApp.delegate = self.savedDelegate;
    method_setImplementation(self.argumentsMethod, self.savedArguments);
    imp_removeBlock(self.testArguments);
    NSUserDefaults *defaults = NSUserDefaults.standardUserDefaults;
    [defaults setVolatileDomain:self.savedRegisteredDefaults forName:NSRegistrationDomain];
    [defaults setVolatileDomain:self.savedArgumentDefaults forName:NSArgumentDomain];
}

// Without it, the next test would prove nothing
- (void)test_finishLaunching_nothingRegistered_appKitOpensFileOfCommandLine {
    [NSApp finishLaunching];
    XCTAssertEqualObjects(self.delegate.openedFiles, @[ @"/etc/hosts" ]);
}

- (void)test_finishLaunching_commandLineFilesIgnored_appKitOpensNothing {
    DdbIgnoreCommandLineFilesInAppKit();
    [NSApp finishLaunching];
    XCTAssertEqualObjects(self.delegate.openedFiles, @[]);
}

- (void)test_openEvent_commandLineFilesIgnored_appKitOpensFile {
    DdbIgnoreCommandLineFilesInAppKit();
    [NSApp finishLaunching];
    [self.delegate.openedFiles removeAllObjects];

    // As from Finder
    NSAppleEventDescriptor *event = [NSAppleEventDescriptor appleEventWithEventClass:kCoreEventClass
                                                                             eventID:kAEOpenDocuments
                                                                    targetDescriptor:NSAppleEventDescriptor.currentProcessDescriptor
                                                                            returnID:kAutoGenerateReturnID
                                                                       transactionID:kAnyTransactionID];
    NSAppleEventDescriptor *files = [NSAppleEventDescriptor listDescriptor];
    [files insertDescriptor:[NSAppleEventDescriptor descriptorWithFileURL:[NSURL fileURLWithPath:@"/etc/hosts"]] atIndex:1];
    [event setParamDescriptor:files forKeyword:keyDirectObject];
    AppleEvent reply = { typeNull, NULL };
    OSErr err = [NSAppleEventManager.sharedAppleEventManager dispatchRawAppleEvent:event.aeDesc
                                                                      withRawReply:&reply
                                                                     handlerRefCon:0];
    XCTAssertEqual(err, noErr);
    XCTAssertEqualObjects(self.delegate.openedFiles, @[ @"/etc/hosts" ]);
}

@end
