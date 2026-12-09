/* Measurement application only. Both variants have the same UIKit shell.
 * The no-SDK mode supplies declarations, never implementations. */
#ifdef AUI_LINK_MODEL
typedef struct { struct {double x,y;} origin; struct {double width,height;} size; } CGRect;
typedef _Bool BOOL;
@class UIApplication, NSString, NSDictionary;
@protocol UIApplicationDelegate
@end
__attribute__((objc_root_class))
@interface NSObject
+ (instancetype)alloc;
+ (instancetype)new;
+ (Class)class;
@end
@interface UIResponder : NSObject
@end
@interface UIView : UIResponder
@end
@interface UIViewController : UIResponder
@property(nonatomic, strong) UIView *view;
- (void)viewDidLoad;
@end
@interface UIWindow : UIView
@property(nonatomic, strong) UIViewController *rootViewController;
- (instancetype)initWithFrame:(CGRect)rect;
- (void)makeKeyAndVisible;
@end
@interface UIScreen : NSObject
+ (instancetype)mainScreen;
- (CGRect)bounds;
@end
extern NSString *NSStringFromClass(Class);
extern int UIApplicationMain(int, char **, NSString *, NSString *);
#else
#import <UIKit/UIKit.h>
#endif
#include "aui_ios_host.h"

#if AUI_MOBILE
typedef struct { AuiContact fingers[16]; int x,y; } SceneData;
void aui_ios_event(void *canvas,void *context,int event,void *payload) {
    SceneData *state=context;
    if(event==AUI_IOS_DRAW) {
        AuiSurface *surface=payload;
        aui_round(surface,&(AuiRect){0,0,surface->width,surface->height},0,0xff172e38);
        aui_round(surface,&(AuiRect){state->x-24,state->y-24,48,48},24,0xff55cad1);
    } else if(event==AUI_IOS_TOUCH) {
        AuiTouchResult point;
        int kind=aui_touch(state->fingers,16,payload,&point);
        if(kind>0 && kind!=AUI_TOUCH_CANCEL && kind!=AUI_TOUCH_CANCEL_ALL) {
            state->x=point.x;
            state->y=point.y;
            aui_ios_redraw(canvas);
        }
    }
#if AUI_MOBILE == 2
    else if(event==AUI_IOS_TEXT) {
        AuiIosText text;
        aui_ios_text_read(payload,0,0,&text);
    }
#endif
}
#endif

@interface Screen : UIViewController {
#if AUI_MOBILE
    SceneData data;
    void *canvas;
#endif
}
@end
@implementation Screen
- (void)viewDidLoad {
    [super viewDidLoad];
#if AUI_MOBILE
    canvas=aui_ios_create((__bridge void *)self.view,&data);
#if AUI_MOBILE == 2
    if(canvas) {
        void *field=aui_ios_text_create(canvas,&(AuiRect){80,260,480,120});
        if(field) aui_ios_text_set(field,"中文",2,0);
    }
#endif
#endif
}
- (void)dealloc {
#if AUI_MOBILE
    if(canvas) aui_ios_destroy(canvas);
#endif
}
@end

@interface Mobile : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation Mobile
- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)options {
    self.window=[[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    self.window.rootViewController=[Screen new];
    [self.window makeKeyAndVisible];
    return 1;
}
@end
int main(int argc,char **argv) {
    @autoreleasepool { return UIApplicationMain(argc,argv,0,NSStringFromClass(Mobile.class)); }
}
