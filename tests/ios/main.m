/* Application-side SDK harness. Nothing here enters libaui.a. */
#import <UIKit/UIKit.h>
#include "aui_ios_host.h"
#include "aui_transaction.h"
#include <assert.h>
#include <limits.h>
#include <stdlib.h>

typedef struct {
    void *canvas, *field;
    AuiIosLayout layout;
    AuiContact contacts[16];
    int x, y;
} Probe;

void aui_ios_event(void *canvas, void *context, int event, void *payload) {
    assert([NSThread isMainThread]);
    Probe *p = context;
    if (event == AUI_IOS_LAYOUT) {
        const AuiIosLayout *l = payload;
        p->layout = *l;
        NSLog(@"aui layout %dx%d scale=%d insets=%d,%d,%d,%d",
              l->width, l->height, l->scale_milli, l->top, l->left, l->bottom, l->right);
    } else if (event == AUI_IOS_DRAW) {
        AuiSurface *s = payload;
        assert(s->pixels && s->stride >= s->width);
        aui_round(s, &(AuiRect){0, 0, s->width, s->height}, 0, 0xff123347);
        aui_round(s, &(AuiRect){p->x-32, p->y-32, 64, 64}, 32, 0xff7beadc);
    } else if (event == AUI_IOS_TOUCH) {
        AuiTouchResult r;
        int kind = aui_touch(p->contacts, 16, payload, &r);
        NSLog(@"aui touch id=%d kind=%d result=%d", ((AuiTouchEvent *)payload)->id,
              ((AuiTouchEvent *)payload)->kind, kind);
        if (kind > 0 && kind != AUI_TOUCH_CANCEL_ALL && kind != AUI_TOUCH_CANCEL) {
            p->x = r.x;
            p->y = r.y;
            aui_ios_redraw(canvas);
        }
    } else if (event == AUI_IOS_TEXT) {
        AuiIosText t;
        int n = aui_ios_text_read(payload, NULL, 0, &t);
        assert(n >= 0 && n < INT_MAX);
        char *utf8 = malloc((size_t)n + 1);
        assert(utf8);
        int copied = aui_ios_text_read(payload, utf8, n+1, &t);
        assert(copied == n);
        AuiTextMap map = {utf8, NULL, 0, n};
        int start = aui_text_index(&map, t.selection_start, AUI_INDEX_UTF16, AUI_INDEX_UTF8);
        assert(t.selection_start < 0 || start >= 0);
        NSLog(@"aui text bytes=%d selection=%d+%d byte=%d marked=%d+%d caret=%d,%d,%d,%d",
              n, t.selection_start, t.selection_length, start, t.marked_start, t.marked_length,
              t.caret.x, t.caret.y, t.caret.w, t.caret.h);
        free(utf8);
    } else {
        NSLog(@"aui lifecycle=%d", event);
    }
}

@interface Controller : UIViewController {
    Probe probe;
    UIView *pane;
}
@end

@implementation Controller
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.systemBackgroundColor;
    pane = [[UIView alloc] initWithFrame:self.view.bounds];
    pane.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:pane];
    UIKeyboardLayoutGuide *keyboard = self.view.keyboardLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [pane.leftAnchor constraintEqualToAnchor:self.view.leftAnchor],
        [pane.rightAnchor constraintEqualToAnchor:self.view.rightAnchor],
        [pane.topAnchor constraintEqualToAnchor:self.view.topAnchor],
        [pane.bottomAnchor constraintEqualToAnchor:keyboard.topAnchor]
    ]];
    probe.canvas = aui_ios_create((__bridge void *)pane, &probe);
    assert(probe.canvas);
    AuiRect initial = {8, 8, 280, 100};
    probe.field = aui_ios_text_create(probe.canvas, &initial);
    assert(probe.field);
    int ok = aui_ios_text_set(probe.field, "中文🙂", 4, 0);
    assert(ok && !aui_ios_text_set(probe.field, "中文🙂", 3, 0));
}
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    if (!probe.field) return;
    CGFloat z = pane.contentScaleFactor;
    UIEdgeInsets insets = pane.safeAreaInsets;
    CGFloat width = pane.bounds.size.width - insets.left - insets.right - 32;
    CGFloat height = MIN(96, pane.bounds.size.height - insets.top - insets.bottom - 24);
    if (width < 1 || height < 1) return;
    AuiRect frame = {(int)((16 + insets.left)*z), (int)((12 + insets.top)*z),
                     (int)(width*z), (int)(height*z)};
    aui_ios_text_frame(probe.field, &frame);
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    aui_ios_text_focus(probe.field, 1);
}
- (void)dealloc {
    aui_ios_text_destroy(probe.field);
    aui_ios_destroy(probe.canvas);
}
@end

@interface Scene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation Scene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session
       options:(UISceneConnectionOptions *)options {
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = [Controller new];
    [self.window makeKeyAndVisible];
    NSLog(@"aui OS=%@ model=%@", UIDevice.currentDevice.systemVersion, UIDevice.currentDevice.model);
}
@end

@interface App : UIResponder <UIApplicationDelegate>
@end
@implementation App
- (UISceneConfiguration *)application:(UIApplication *)application
        configurationForConnectingSceneSession:(UISceneSession *)session
        options:(UISceneConnectionOptions *)options {
    UISceneConfiguration *config = [[UISceneConfiguration alloc] initWithName:@"Main"
                                                                 sessionRole:session.role];
    config.delegateClass = Scene.class;
    return config;
}
@end

int main(int argc, char **argv) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(App.class));
    }
}
