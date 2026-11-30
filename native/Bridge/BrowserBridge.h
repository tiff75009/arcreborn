#import <Cocoa/Cocoa.h>
#import <notify.h>
NS_ASSUME_NONNULL_BEGIN
// Implemented by the application; all requests originate in the native page menu.
@protocol BrowserTranslationPresenter <NSObject>
- (void)translateSelection:(NSString *)text owner:(NSString *)owner inWindow:(NSWindow *)window NS_SWIFT_UI_ACTOR NS_SWIFT_NAME(translateSelection(_:owner:in:));
- (void)translatePageStrings:(NSArray<NSString *> *)texts hint:(NSString *)hint owner:(NSString *)owner inView:(NSView *)view
                      update:(void (^)(NSInteger index, NSString *text))update completion:(void (^)(NSString * _Nullable errorMessage))completion
    NS_SWIFT_UI_ACTOR NS_SWIFT_NAME(translatePage(_:hint:owner:in:update:completion:));
- (void)cancelInlineTranslation:(NSString *)owner NS_SWIFT_UI_ACTOR NS_SWIFT_NAME(cancelInlineTranslation(_:));
- (void)showTranslationNotice:(NSString *)message inWindow:(NSWindow *)window NS_SWIFT_UI_ACTOR NS_SWIFT_NAME(showTranslationNotice(_:in:));
- (void)dismissTranslationForOwner:(NSString *)owner NS_SWIFT_UI_ACTOR NS_SWIFT_NAME(dismissTranslation(for:));
@end
@protocol BrowserEngineDelegate <NSObject>
- (void)browserTitleChanged:(NSString *)tabID title:(NSString *)title NS_SWIFT_NAME(browserTitleChanged(_:title:));
- (void)browserURLChanged:(NSString *)tabID url:(NSString *)url NS_SWIFT_NAME(browserURLChanged(_:url:));
- (void)browserLoadingChanged:(NSString *)tabID loading:(BOOL)loading back:(BOOL)back forward:(BOOL)forward NS_SWIFT_NAME(browserLoadingChanged(_:loading:back:forward:));
- (void)browserFailed:(NSString *)tabID code:(NSString *)code host:(nullable NSString *)host NS_SWIFT_NAME(browserFailed(_:code:host:));
- (void)browserRequestedNewTab:(NSString *)url sourceTab:(NSString *)tabID NS_SWIFT_NAME(browserRequestedNewTab(_:sourceTab:));
- (void)browserClosed:(NSString *)tabID NS_SWIFT_NAME(browserClosed(_:));
@optional
- (void)browserFullscreenChanged:(NSString *)tabID fullscreen:(BOOL)fullscreen NS_SWIFT_NAME(browserFullscreenChanged(_:fullscreen:));
- (void)browserPasswordPrompt:(NSString *)tabID request:(uint64_t)request origin:(NSString *)origin username:(NSString *)username kind:(NSInteger)kind NS_SWIFT_NAME(browserPasswordPrompt(_:request:origin:username:kind:));
- (void)browserFindResult:(NSString *)tabID position:(NSInteger)position total:(NSInteger)total NS_SWIFT_NAME(browserFindResult(_:position:total:));
- (void)browserWillClose:(NSString *)tabID NS_SWIFT_NAME(browserWillClose(_:));
- (void)browserSiteDocumentChanged:(NSString *)tabID NS_SWIFT_NAME(browserSiteDocumentChanged(_:));
// Only authentication windows implement this. Consult it before filtering a
// main-frame navigation so a custom scheme never has to be opened by the OS.
- (BOOL)browserShouldCancelAuthenticationNavigation:(NSString *)tabID url:(NSString *)url NS_SWIFT_NAME(browserShouldCancelAuthenticationNavigation(_:url:));
- (void)browserSoundChanged:(NSString *)tabID audible:(BOOL)audible muted:(BOOL)muted NS_SWIFT_NAME(browserSoundChanged(_:audible:muted:));
- (void)browserInboxChanged:(NSString *)tabID document:(NSString *)document unread:(BOOL)unread NS_SWIFT_NAME(browserInboxChanged(_:document:unread:));
- (void)browserLoadProgress:(NSString *)tabID fraction:(double)fraction NS_SWIFT_NAME(browserLoadProgress(_:fraction:));
- (void)browserRequestedPrivateWindow:(NSString *)url sourceTab:(NSString *)tabID NS_SWIFT_NAME(browserRequestedPrivateWindow(_:sourceTab:));
- (void)browserRequestedNewWindow:(NSString *)url sourceTab:(NSString *)tabID NS_SWIFT_NAME(browserRequestedNewWindow(_:sourceTab:));
- (nullable NSDictionary<NSString *, id> *)browserPreparePopup:(NSString *)url sourceTab:(NSString *)tabID active:(BOOL)active NS_SWIFT_NAME(browserPreparePopup(_:sourceTab:active:));
- (void)browserPictureInPictureReturn:(NSString *)tabID NS_SWIFT_NAME(browserPictureInPictureReturn(_:));
- (void)browserExtensionInstalled:(NSString *)identifier name:(NSString *)name profile:(NSString *)profile NS_SWIFT_NAME(browserExtensionInstalled(_:name:profile:));
- (nullable NSDictionary<NSString *, id> *)browserPrepareExtensionTab:(NSString *)sourceTab active:(BOOL)active pinned:(BOOL)pinned index:(NSInteger)index aboveSource:(BOOL)aboveSource NS_SWIFT_NAME(browserPrepareExtensionTab(_:active:pinned:index:aboveSource:));
- (void)browserExtensionTabCreated:(NSString *)tabID success:(BOOL)success NS_SWIFT_NAME(browserExtensionTabCreated(_:success:));
- (void)browserDownloadUpdated:(NSString *)tabID values:(NSDictionary<NSString *, id> *)values NS_SWIFT_NAME(browserDownloadUpdated(_:values:));
- (BOOL)browserUndoRequested;
- (void)browserFaviconChanged:(NSString *)tabID document:(NSString *)document image:(NSImage *)image NS_SWIFT_NAME(browserFaviconChanged(_:document:image:));
- (void)browserCloseCancelled:(NSString *)tabID NS_SWIFT_NAME(browserCloseCancelled(_:));
- (nullable NSDictionary<NSString *, id> *)browserPreparePopup:(NSString *)url sourceTab:(NSString *)tabID NS_SWIFT_NAME(browserPreparePopup(_:sourceTab:));
@end
@interface BrowserEngine : NSObject
@property(nonatomic, weak, nullable) id<BrowserEngineDelegate> delegate;
+ (BOOL)startWithCachePath:(NSString *)cachePath NS_SWIFT_NAME(start(cachePath:));
+ (void)shutdown;
+ (void)requestQuit;
+ (void)stopMessageLoop;
+ (void)runMessageLoop;
+ (NSString *)chromiumVersion;
+ (NSApplication *)createApplication;
+ (NSString *)currentDownloadDirectory NS_SWIFT_NAME(currentDownloadDirectory());
+ (BOOL)asksForDownloadLocation NS_SWIFT_NAME(asksForDownloadLocation());
+ (BOOL)changeDownloadDirectory:(NSString *)path NS_SWIFT_NAME(changeDownloadDirectory(_:));
+ (BOOL)changeDownloadPrompt:(BOOL)ask NS_SWIFT_NAME(changeDownloadPrompt(_:));
+ (nullable NSURL *)historyImportDirectoryForProfile:(NSString *)profile initialize:(BOOL)initialize NS_SWIFT_NAME(historyImportDirectory(for:initialize:));
- (BOOL)registerPrivateProfile:(NSString *)profileID;
- (void)releasePrivateProfile:(NSString *)profileID;
- (void)updateLanguages;
- (BOOL)setSearchProvider:(NSInteger)identifier name:(NSString *)name keyword:(NSString *)keyword templateURL:(NSString *)url forProfile:(NSString *)profile NS_SWIFT_NAME(setSearchProvider(_:name:keyword:templateURL:profile:));
- (BOOL)updateCredentialPreferences;
- (BOOL)respondToPasswordPrompt:(uint64_t)request tab:(NSString *)tabID action:(NSInteger)action NS_SWIFT_NAME(respondToPasswordPrompt(_:tab:action:));
- (BOOL)createTab:(NSString *)tabID profile:(NSString *)profileID url:(NSString *)url inView:(NSView *)container NS_SWIFT_NAME(createTab(_:profile:url:container:));
- (BOOL)createTab:(NSString *)tabID profile:(NSString *)profileID url:(NSString *)url archiveHistory:(nullable NSData *)history inView:(NSView *)container NS_SWIFT_NAME(createTab(_:profile:url:archiveHistory:container:));
- (nullable NSData *)historyForTab:(NSString *)tabID address:(NSString *)url NS_SWIFT_NAME(history(forTab:address:));
- (void)navigateTab:(NSString *)tabID url:(NSString *)url;
- (void)resizeTab:(NSString *)tabID inView:(NSView *)container NS_SWIFT_NAME(resizeTab(_:container:));
- (void)setTab:(NSString *)tabID visible:(BOOL)visible;
- (void)focusTab:(NSString *)tabID;
- (void)toggleMute:(NSString *)tabID;
- (void)requestPictureInPicture:(NSString *)tabID automatic:(BOOL)automatic completion:(void (^)(NSString *))completion NS_SWIFT_NAME(requestPictureInPicture(_:automatic:completion:));
- (void)closePictureInPicture:(NSString *)tabID NS_SWIFT_NAME(closePictureInPicture(_:));
- (BOOL)hasPictureInPicture:(NSString *)tabID NS_SWIFT_NAME(hasPictureInPicture(_:));
- (void)goBack:(NSString *)tabID;
- (void)goForward:(NSString *)tabID;
- (void)reload:(NSString *)tabID;
- (void)reloadIgnoringCache:(NSString *)tabID;
- (double)zoomLevel:(NSString *)tabID;
- (void)setZoomLevel:(NSString *)tabID level:(double)level;
- (BOOL)canSavePage:(NSString *)tabID;
- (void)savePage:(NSString *)tabID;
- (void)printPage:(NSString *)tabID;
- (void)stop:(NSString *)tabID;
- (void)closeTab:(NSString *)tabID;
- (BOOL)hasTabHistory:(NSString *)tabID;
- (BOOL)canSleepTab:(NSString *)tabID address:(NSString *)address NS_SWIFT_NAME(canSleepTab(_:address:));
- (void)tryAutoArchiveTab:(NSString *)tabID;
- (void)discardTab:(NSString *)tabID;
- (void)findInTab:(NSString *)tabID text:(NSString *)text forward:(BOOL)forward next:(BOOL)next;
- (void)stopFinding:(NSString *)tabID;
- (nullable NSDictionary<NSString *, id> *)extensionSettingsForProfile:(NSString *)profile NS_SWIFT_NAME(extensionSettings(profile:));
- (BOOL)restoreStoreExtensions:(NSArray<NSString *> *)identifiers withdrawPending:(NSArray<NSString *> *)withdrawn profile:(NSString *)profile NS_SWIFT_NAME(restoreStoreExtensions(_:withdrawPending:profile:));
- (BOOL)setExtensionPinned:(NSString *)identifier profile:(NSString *)profile pinned:(BOOL)pinned NS_SWIFT_NAME(setExtensionPinned(_:profile:pinned:));
- (NSInteger)activateExtension:(NSString *)identifier forTab:(NSString *)tabID anchor:(NSRect)screenAnchor NS_SWIFT_NAME(activateExtension(_:tab:anchor:));
- (void)closeExtensionPopup;
- (nullable NSDictionary<NSString *, id> *)certificateInfoForTab:(NSString *)tabID NS_SWIFT_NAME(certificateInfo(forTab:));
- (BOOL)hasDeveloperTools:(NSString *)tabID;
- (void)toggleDeveloperTools:(NSString *)tabID;
- (NSString *)developerToolForTab:(NSString *)tabID NS_SWIFT_NAME(developerTool(forTab:));
- (void)toggleDeveloperTool:(NSString *)tool forTab:(NSString *)tabID NS_SWIFT_NAME(toggleDeveloperTool(_:forTab:));
- (void)closeDeveloperTools:(NSString *)tabID;
- (void)capturePage:(NSString *)tabID completion:(void (^)(NSData * _Nullable))completion NS_SWIFT_NAME(capturePage(_:completion:));
- (void)captureFullPage:(NSString *)tabID completion:(void (^)(NSData * _Nullable))completion NS_SWIFT_NAME(captureFullPage(_:completion:));
- (void)checkIdleTab:(NSString *)tabID forSleep:(BOOL)forSleep completion:(void (^)(BOOL))completion NS_SWIFT_NAME(checkIdleTab(_:forSleep:completion:));
- (NSView * _Nullable)captureViewForTab:(NSString *)tabID NS_SWIFT_NAME(captureView(forTab:));
- (void)captureElementAtPoint:(NSPoint)point forTab:(NSString *)tabID completion:(void (^)(NSDictionary * _Nullable))completion NS_SWIFT_NAME(captureElement(at:forTab:completion:));
- (void)setPageInputSuppressed:(BOOL)suppressed forTab:(NSString *)tabID;
- (void)exitPageFullscreen:(NSString *)tabID NS_SWIFT_NAME(exitPageFullscreen(_:));
- (BOOL)siteMatchesTab:(NSString *)tabID address:(NSString *)address profile:(NSString *)profileID NS_SWIFT_NAME(siteMatches(tab:address:profile:));
- (NSDictionary<NSString *, id> * _Nullable)sitePermissionsForTab:(NSString *)tabID address:(NSString *)address profile:(NSString *)profileID NS_SWIFT_NAME(sitePermissions(tab:address:profile:));
- (void)clearCacheForTab:(NSString *)tabID address:(NSString *)address profile:(NSString *)profileID completion:(void (^)(BOOL))completion NS_SWIFT_NAME(clearCache(forTab:address:profile:completion:));
- (void)clearCookiesForTab:(NSString *)tabID address:(NSString *)address profile:(NSString *)profileID completion:(void (^)(BOOL))completion NS_SWIFT_NAME(clearCookies(forTab:address:profile:completion:));
- (void)identifyLegacyDownload:(uint32_t)identifier source:(NSString *)source partial:(NSString *)partial profile:(NSString *)profile completion:(void (^)(NSString * _Nullable))completion NS_SWIFT_NAME(identifyLegacyDownload(_:source:partial:profile:completion:));
- (void)recoverDownload:(NSString *)source originalURL:(NSString *)originalURL guid:(NSString *)guid profile:(NSString *)profile update:(void (^)(NSDictionary<NSString *, id> * _Nullable))update NS_SWIFT_NAME(recoverDownload(_:originalURL:guid:profile:update:));
- (void)controlDownload:(NSUInteger)identifier action:(NSString *)action NS_SWIFT_NAME(controlDownload(_:action:));
- (void)setAppearanceMode:(NSInteger)mode;
- (BOOL)showExtensionStoreForProfile:(NSString *)profileID name:(NSString *)name address:(NSString *)address NS_SWIFT_NAME(showExtensionStore(profile:name:address:));
- (BOOL)showExtensionsForProfile:(NSString *)profileID name:(NSString *)name store:(BOOL)store NS_SWIFT_NAME(showExtensions(profile:name:store:));
@end
NS_ASSUME_NONNULL_END
