.class final Lorg/auilib/Delegate;
.super Landroid/view/View$AccessibilityDelegate;

.field private final provider:Lorg/auilib/Access;

.method constructor <init>(Lorg/auilib/Access;)V
    .locals 0
    invoke-direct {p0}, Landroid/view/View$AccessibilityDelegate;-><init>()V
    iput-object p1, p0, Lorg/auilib/Delegate;->provider:Lorg/auilib/Access;
    return-void
.end method

.method public getAccessibilityNodeProvider(Landroid/view/View;)Landroid/view/accessibility/AccessibilityNodeProvider;
    .locals 1
    iget-object v0, p0, Lorg/auilib/Delegate;->provider:Lorg/auilib/Access;
    return-object v0
.end method
