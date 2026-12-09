.class public final Lorg/auilib/Access;
.super Landroid/view/accessibility/AccessibilityNodeProvider;

# A snapshot is committed as a unit. A null entry denotes a hidden branch.
# Values are framework objects only, with no retained native text pointers.
.field private final host:Landroid/view/View;
.field private final manager:Landroid/view/accessibility/AccessibilityManager;
.field private final packageName:Ljava/lang/String;
.field private final origin:[I
.field private final importance:I
.field private activity:J
.field private nodes:Landroid/util/SparseArray;
.field private actions:Landroid/util/SparseIntArray;
.field private staged:Landroid/util/SparseArray;
.field private stagedActions:Landroid/util/SparseIntArray;
.field private nextFocus:I
.field private inputFocus:I
.field private accessFocus:I

.method private static native dispatch(JIII)Z
.end method

.method public constructor <init>(Landroid/app/Activity;J)V
    .locals 2
    invoke-direct {p0}, Landroid/view/accessibility/AccessibilityNodeProvider;-><init>()V
    iput-wide p2, p0, Lorg/auilib/Access;->activity:J
    invoke-virtual {p1}, Landroid/app/Activity;->getWindow()Landroid/view/Window;
    move-result-object v0
    invoke-virtual {v0}, Landroid/view/Window;->getDecorView()Landroid/view/View;
    move-result-object v0
    iput-object v0, p0, Lorg/auilib/Access;->host:Landroid/view/View;
    invoke-virtual {v0}, Landroid/view/View;->getImportantForAccessibility()I
    move-result v1
    iput v1, p0, Lorg/auilib/Access;->importance:I
    invoke-virtual {p1}, Landroid/app/Activity;->getPackageName()Ljava/lang/String;
    move-result-object v0
    iput-object v0, p0, Lorg/auilib/Access;->packageName:Ljava/lang/String;
    const-string v0, "accessibility"
    invoke-virtual {p1, v0}, Landroid/app/Activity;->getSystemService(Ljava/lang/String;)Ljava/lang/Object;
    move-result-object v0
    check-cast v0, Landroid/view/accessibility/AccessibilityManager;
    iput-object v0, p0, Lorg/auilib/Access;->manager:Landroid/view/accessibility/AccessibilityManager;
    const/4 v0, 0x2
    new-array v0, v0, [I
    iput-object v0, p0, Lorg/auilib/Access;->origin:[I
    new-instance v0, Landroid/util/SparseArray;
    invoke-direct {v0}, Landroid/util/SparseArray;-><init>()V
    iput-object v0, p0, Lorg/auilib/Access;->nodes:Landroid/util/SparseArray;
    return-void
.end method

.method public install()V
    .locals 2
    iget-object v0, p0, Lorg/auilib/Access;->host:Landroid/view/View;
    new-instance v1, Lorg/auilib/Delegate;
    invoke-direct {v1, p0}, Lorg/auilib/Delegate;-><init>(Lorg/auilib/Access;)V
    invoke-virtual {v0, v1}, Landroid/view/View;->setAccessibilityDelegate(Landroid/view/View$AccessibilityDelegate;)V
    const/4 v1, 0x1
    invoke-virtual {v0, v1}, Landroid/view/View;->setImportantForAccessibility(I)V
    return-void
.end method

.method public release()V
    .locals 3
    const-wide/16 v0, 0x0
    iput-wide v0, p0, Lorg/auilib/Access;->activity:J
    iget-object v1, p0, Lorg/auilib/Access;->nodes:Landroid/util/SparseArray;
    invoke-virtual {v1}, Landroid/util/SparseArray;->clear()V
    iget-object v1, p0, Lorg/auilib/Access;->host:Landroid/view/View;
    const/4 v2, 0x0
    invoke-virtual {v1, v2}, Landroid/view/View;->setAccessibilityDelegate(Landroid/view/View$AccessibilityDelegate;)V
    iget v2, p0, Lorg/auilib/Access;->importance:I
    invoke-virtual {v1, v2}, Landroid/view/View;->setImportantForAccessibility(I)V
    return-void
.end method

.method public begin()V
    .locals 7
    const/4 v0, 0x0
    iput v0, p0, Lorg/auilib/Access;->nextFocus:I
    new-instance v1, Landroid/util/SparseIntArray;
    invoke-direct {v1}, Landroid/util/SparseIntArray;-><init>()V
    iput-object v1, p0, Lorg/auilib/Access;->stagedActions:Landroid/util/SparseIntArray;
    new-instance v1, Landroid/util/SparseArray;
    invoke-direct {v1}, Landroid/util/SparseArray;-><init>()V
    iput-object v1, p0, Lorg/auilib/Access;->staged:Landroid/util/SparseArray;
    iget-object v2, p0, Lorg/auilib/Access;->host:Landroid/view/View;
    invoke-static {v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->obtain(Landroid/view/View;)Landroid/view/accessibility/AccessibilityNodeInfo;
    move-result-object v3
    const/4 v4, -0x1
    invoke-virtual {v1, v4, v3}, Landroid/util/SparseArray;->put(ILjava/lang/Object;)V
    iget-object v4, p0, Lorg/auilib/Access;->packageName:Ljava/lang/String;
    invoke-virtual {v3, v4}, Landroid/view/accessibility/AccessibilityNodeInfo;->setPackageName(Ljava/lang/CharSequence;)V
    const-string v4, "android.view.View"
    invoke-virtual {v3, v4}, Landroid/view/accessibility/AccessibilityNodeInfo;->setClassName(Ljava/lang/CharSequence;)V
    const/4 v4, 0x1
    invoke-virtual {v3, v4}, Landroid/view/accessibility/AccessibilityNodeInfo;->setVisibleToUser(Z)V
    invoke-virtual {v3, v4}, Landroid/view/accessibility/AccessibilityNodeInfo;->setEnabled(Z)V
    invoke-virtual {v2}, Landroid/view/View;->getWidth()I
    move-result v4
    invoke-virtual {v2}, Landroid/view/View;->getHeight()I
    move-result v5
    new-instance v6, Landroid/graphics/Rect;
    invoke-direct {v6, v0, v0, v4, v5}, Landroid/graphics/Rect;-><init>(IIII)V
    invoke-virtual {v3, v6}, Landroid/view/accessibility/AccessibilityNodeInfo;->setBoundsInParent(Landroid/graphics/Rect;)V
    iget-object v1, p0, Lorg/auilib/Access;->origin:[I
    invoke-virtual {v2, v1}, Landroid/view/View;->getLocationOnScreen([I)V
    aget v4, v1, v0
    const/4 v0, 0x1
    aget v5, v1, v0
    invoke-virtual {v6, v4, v5}, Landroid/graphics/Rect;->offset(II)V
    invoke-virtual {v3, v6}, Landroid/view/accessibility/AccessibilityNodeInfo;->setBoundsInScreen(Landroid/graphics/Rect;)V
    return-void
.end method

# x, y, width, height are relative to the application's drawing surface.
.method private bounds(Landroid/view/accessibility/AccessibilityNodeInfo;Landroid/view/accessibility/AccessibilityNodeInfo;[I)V
    .locals 7
    const/4 v0, 0x4
    aget v1, p3, v0
    const/4 v0, 0x5
    aget v2, p3, v0
    const/4 v0, 0x6
    aget v3, p3, v0
    const/4 v0, 0x7
    aget v4, p3, v0
    add-int/2addr v3, v1
    add-int/2addr v4, v2
    new-instance v0, Landroid/graphics/Rect;
    invoke-direct {v0, v1, v2, v3, v4}, Landroid/graphics/Rect;-><init>(IIII)V
    iget-object v1, p0, Lorg/auilib/Access;->origin:[I
    const/4 v2, 0x0
    aget v3, v1, v2
    const/4 v2, 0x1
    aget v4, v1, v2
    invoke-virtual {v0, v3, v4}, Landroid/graphics/Rect;->offset(II)V
    invoke-virtual {p1, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setBoundsInScreen(Landroid/graphics/Rect;)V
    new-instance v1, Landroid/graphics/Rect;
    invoke-direct {v1}, Landroid/graphics/Rect;-><init>()V
    invoke-virtual {p2, v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->getBoundsInScreen(Landroid/graphics/Rect;)V
    iget v3, v1, Landroid/graphics/Rect;->left:I
    iget v4, v1, Landroid/graphics/Rect;->top:I
    neg-int v3, v3
    neg-int v4, v4
    invoke-virtual {v0, v3, v4}, Landroid/graphics/Rect;->offset(II)V
    invoke-virtual {p1, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setBoundsInParent(Landroid/graphics/Rect;)V
    return-void
.end method

.method private static role(Landroid/view/accessibility/AccessibilityNodeInfo;[I)V
    .locals 6
    const/4 v0, 0x2
    aget v0, p1, v0
    packed-switch v0, :roles
    const-string v0, "android.widget.TextView"
    goto :set
:button
    const-string v0, "android.widget.Button"
    goto :set
:field
    const/4 v0, 0x1
    invoke-virtual {p0, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setEditable(Z)V
    invoke-virtual {p0}, Landroid/view/accessibility/AccessibilityNodeInfo;->getText()Ljava/lang/CharSequence;
    move-result-object v0
    invoke-static {v0}, Landroid/text/TextUtils;->isEmpty(Ljava/lang/CharSequence;)Z
    move-result v0
    if-nez v0, :selection
    sget v0, Landroid/os/Build$VERSION;->SDK_INT:I
    const/16 v1, 0x1a
    if-lt v0, v1, :selection
    invoke-virtual {p0}, Landroid/view/accessibility/AccessibilityNodeInfo;->getContentDescription()Ljava/lang/CharSequence;
    move-result-object v0
    invoke-virtual {p0, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setHintText(Ljava/lang/CharSequence;)V
:selection
    const/16 v0, 0x9
    aget v0, p1, v0
    if-ltz v0, :fieldClass
    const/16 v1, 0xa
    aget v1, p1, v1
    if-ltz v1, :fieldClass
    invoke-virtual {p0, v1, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setTextSelection(II)V
:fieldClass
    const-string v0, "android.widget.EditText"
    goto :set
:toggle
    const/4 v0, 0x1
    invoke-virtual {p0, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setCheckable(Z)V
    const/4 v0, 0x3
    aget v0, p1, v0
    and-int/lit8 v0, v0, 0x8
    if-eqz v0, :unchecked
    const/4 v0, 0x1
:unchecked
    invoke-virtual {p0, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setChecked(Z)V
    const-string v0, "android.widget.Switch"
    goto :set
:progress
    const/16 v0, 0xb
    aget v0, p1, v0
    const/4 v1, 0x0
    const/16 v2, 0x3e8
    invoke-static {v1, v0}, Ljava/lang/Math;->max(II)I
    move-result v0
    invoke-static {v2, v0}, Ljava/lang/Math;->min(II)I
    move-result v0
    int-to-float v0, v0
    # aui_progress uses thousandths. Give TalkBack a percentage rather
    # than an unexplained integer such as "630".
    const/high16 v2, 0x41200000
    div-float/2addr v0, v2
    const/high16 v2, 0x42c80000
    const/4 v3, 0x2
    invoke-static {v3, v1, v2, v0}, Landroid/view/accessibility/AccessibilityNodeInfo$RangeInfo;->obtain(IFFF)Landroid/view/accessibility/AccessibilityNodeInfo$RangeInfo;
    move-result-object v0
    invoke-virtual {p0, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setRangeInfo(Landroid/view/accessibility/AccessibilityNodeInfo$RangeInfo;)V
    const-string v0, "android.widget.ProgressBar"
    goto :set
:menu
    const-string v0, "android.widget.PopupMenu"
    goto :set
:list
    const-string v0, "android.widget.ListView"
    goto :set
:item
    const-string v0, "android.widget.CheckedTextView"
:set
    invoke-virtual {p0, v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->setClassName(Ljava/lang/CharSequence;)V
    return-void
:roles
    .packed-switch 0x1
        :button
        :field
        :toggle
        :progress
        :menu
        :list
        :item
    .end packed-switch
.end method

# Metadata: id,parent,role,flags,x,y,w,h,action,caret16,anchor16,level.
.method public item([ILjava/lang/String;Ljava/lang/String;)Z
    .locals 10
    iget-object v0, p0, Lorg/auilib/Access;->staged:Landroid/util/SparseArray;
    const/4 v1, 0x0
    aget v1, p1, v1
    if-lez v1, :bad
    invoke-virtual {v0, v1}, Landroid/util/SparseArray;->indexOfKey(I)I
    move-result v2
    if-gez v2, :bad
    const/4 v2, 0x2
    aget v2, p1, v2
    if-lez v2, :bad
    const/16 v3, 0x8
    if-gt v2, v3, :bad
    const/4 v2, 0x1
    aget v2, p1, v2
    if-ltz v2, :bad
    if-nez v2, :lookup
    const/4 v2, -0x1
:lookup
    invoke-virtual {v0, v2}, Landroid/util/SparseArray;->indexOfKey(I)I
    move-result v3
    if-ltz v3, :bad
    invoke-virtual {v0, v3}, Landroid/util/SparseArray;->valueAt(I)Ljava/lang/Object;
    move-result-object v3
    check-cast v3, Landroid/view/accessibility/AccessibilityNodeInfo;
    if-eqz v3, :hidden
    const/4 v4, 0x3
    aget v4, p1, v4
    and-int/lit8 v5, v4, 0x10
    if-nez v5, :hidden
    iget-object v5, p0, Lorg/auilib/Access;->host:Landroid/view/View;
    invoke-static {v5, v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->obtain(Landroid/view/View;I)Landroid/view/accessibility/AccessibilityNodeInfo;
    move-result-object v6
    invoke-virtual {v0, v1, v6}, Landroid/util/SparseArray;->put(ILjava/lang/Object;)V
    invoke-virtual {v6, v5, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setParent(Landroid/view/View;I)V
    invoke-virtual {v3, v5, v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->addChild(Landroid/view/View;I)V
    invoke-direct {p0, v6, v3, p1}, Lorg/auilib/Access;->bounds(Landroid/view/accessibility/AccessibilityNodeInfo;Landroid/view/accessibility/AccessibilityNodeInfo;[I)V
    iget-object v2, p0, Lorg/auilib/Access;->packageName:Ljava/lang/String;
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setPackageName(Ljava/lang/CharSequence;)V
    const/4 v2, 0x1
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setVisibleToUser(Z)V
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setImportantForAccessibility(Z)V
    invoke-virtual {v6, p2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setContentDescription(Ljava/lang/CharSequence;)V
    invoke-virtual {v6, p3}, Landroid/view/accessibility/AccessibilityNodeInfo;->setText(Ljava/lang/CharSequence;)V
    and-int/lit8 v3, v4, 0x1
    invoke-virtual {v6, v3}, Landroid/view/accessibility/AccessibilityNodeInfo;->setPassword(Z)V
    invoke-static {v6, p1}, Lorg/auilib/Access;->role(Landroid/view/accessibility/AccessibilityNodeInfo;[I)V
    and-int/lit8 v3, v4, 0x2
    if-nez v3, :ok
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setEnabled(Z)V
    const/16 v3, 0x8
    aget v3, p1, v3
    if-eqz v3, :focus
    iget-object v5, p0, Lorg/auilib/Access;->stagedActions:Landroid/util/SparseIntArray;
    invoke-virtual {v5, v1, v3}, Landroid/util/SparseIntArray;->put(II)V
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setClickable(Z)V
    const/16 v5, 0x10
    invoke-virtual {v6, v5}, Landroid/view/accessibility/AccessibilityNodeInfo;->addAction(I)V
:focus
    and-int/lit8 v4, v4, 0x4
    if-eqz v4, :unfocused
    iget v5, p0, Lorg/auilib/Access;->nextFocus:I
    if-nez v5, :bad
    iput v1, p0, Lorg/auilib/Access;->nextFocus:I
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setFocused(Z)V
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setFocusable(Z)V
    if-eqz v3, :ok
    const/4 v2, 0x2
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->addAction(I)V
    goto :ok
:unfocused
    if-eqz v3, :ok
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->setFocusable(Z)V
    invoke-virtual {v6, v2}, Landroid/view/accessibility/AccessibilityNodeInfo;->addAction(I)V
    goto :ok
:hidden
    const/4 v3, 0x0
    invoke-virtual {v0, v1, v3}, Landroid/util/SparseArray;->put(ILjava/lang/Object;)V
:ok
    const/4 v0, 0x1
    return v0
:bad
    const/4 v0, 0x0
    return v0
.end method

.method private emit(II)V
    .locals 5
    iget-object v0, p0, Lorg/auilib/Access;->manager:Landroid/view/accessibility/AccessibilityManager;
    invoke-virtual {v0}, Landroid/view/accessibility/AccessibilityManager;->isEnabled()Z
    move-result v1
    if-eqz v1, :done
    iget-object v1, p0, Lorg/auilib/Access;->nodes:Landroid/util/SparseArray;
    invoke-virtual {v1, p1}, Landroid/util/SparseArray;->get(I)Ljava/lang/Object;
    move-result-object v1
    check-cast v1, Landroid/view/accessibility/AccessibilityNodeInfo;
    if-eqz v1, :done
    invoke-static {p2}, Landroid/view/accessibility/AccessibilityEvent;->obtain(I)Landroid/view/accessibility/AccessibilityEvent;
    move-result-object v2
    iget-object v3, p0, Lorg/auilib/Access;->host:Landroid/view/View;
    invoke-virtual {v2, v3, p1}, Landroid/view/accessibility/AccessibilityEvent;->setSource(Landroid/view/View;I)V
    iget-object v3, p0, Lorg/auilib/Access;->packageName:Ljava/lang/String;
    invoke-virtual {v2, v3}, Landroid/view/accessibility/AccessibilityEvent;->setPackageName(Ljava/lang/CharSequence;)V
    invoke-virtual {v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->getClassName()Ljava/lang/CharSequence;
    move-result-object v3
    invoke-virtual {v2, v3}, Landroid/view/accessibility/AccessibilityEvent;->setClassName(Ljava/lang/CharSequence;)V
    invoke-virtual {v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->getContentDescription()Ljava/lang/CharSequence;
    move-result-object v3
    invoke-virtual {v2, v3}, Landroid/view/accessibility/AccessibilityEvent;->setContentDescription(Ljava/lang/CharSequence;)V
    invoke-virtual {v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->isPassword()Z
    move-result v3
    invoke-virtual {v2, v3}, Landroid/view/accessibility/AccessibilityEvent;->setPassword(Z)V
    invoke-virtual {v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->isEnabled()Z
    move-result v3
    invoke-virtual {v2, v3}, Landroid/view/accessibility/AccessibilityEvent;->setEnabled(Z)V
    const/16 v3, 0x800
    if-ne p2, v3, :send
    const/4 v3, 0x1
    invoke-virtual {v2, v3}, Landroid/view/accessibility/AccessibilityEvent;->setContentChangeTypes(I)V
:send
    invoke-virtual {v0, v2}, Landroid/view/accessibility/AccessibilityManager;->sendAccessibilityEvent(Landroid/view/accessibility/AccessibilityEvent;)V
:done
    return-void
.end method

.method public commit()V
    .locals 5
    iget v0, p0, Lorg/auilib/Access;->accessFocus:I
    iget-object v1, p0, Lorg/auilib/Access;->staged:Landroid/util/SparseArray;
    if-eqz v0, :swap
    invoke-virtual {v1, v0}, Landroid/util/SparseArray;->get(I)Ljava/lang/Object;
    move-result-object v2
    if-nez v2, :swap
    const/4 v2, 0x0
    iput v2, p0, Lorg/auilib/Access;->accessFocus:I
    const v2, 0x10000
    invoke-direct {p0, v0, v2}, Lorg/auilib/Access;->emit(II)V
:swap
    iput-object v1, p0, Lorg/auilib/Access;->nodes:Landroid/util/SparseArray;
    iget-object v1, p0, Lorg/auilib/Access;->stagedActions:Landroid/util/SparseIntArray;
    iput-object v1, p0, Lorg/auilib/Access;->actions:Landroid/util/SparseIntArray;
    iget v0, p0, Lorg/auilib/Access;->inputFocus:I
    iget v1, p0, Lorg/auilib/Access;->nextFocus:I
    iput v1, p0, Lorg/auilib/Access;->inputFocus:I
    const/4 v2, -0x1
    const/16 v3, 0x800
    invoke-direct {p0, v2, v3}, Lorg/auilib/Access;->emit(II)V
    if-eq v0, v1, :done
    if-eqz v1, :done
    const/16 v2, 0x8
    invoke-direct {p0, v1, v2}, Lorg/auilib/Access;->emit(II)V
:done
    return-void
.end method

.method public createAccessibilityNodeInfo(I)Landroid/view/accessibility/AccessibilityNodeInfo;
    .locals 3
    iget-object v0, p0, Lorg/auilib/Access;->nodes:Landroid/util/SparseArray;
    invoke-virtual {v0, p1}, Landroid/util/SparseArray;->get(I)Ljava/lang/Object;
    move-result-object v0
    check-cast v0, Landroid/view/accessibility/AccessibilityNodeInfo;
    if-eqz v0, :done
    invoke-static {v0}, Landroid/view/accessibility/AccessibilityNodeInfo;->obtain(Landroid/view/accessibility/AccessibilityNodeInfo;)Landroid/view/accessibility/AccessibilityNodeInfo;
    move-result-object v0
    # Window IDs are assigned when an accessibility service connects.
    # A snapshot may predate that connection or a service restart.
    iget-object v1, p0, Lorg/auilib/Access;->host:Landroid/view/View;
    invoke-virtual {v0, v1, p1}, Landroid/view/accessibility/AccessibilityNodeInfo;->setSource(Landroid/view/View;I)V
    if-lez p1, :done
    iget v1, p0, Lorg/auilib/Access;->accessFocus:I
    if-ne v1, p1, :unfocused
    const/4 v1, 0x1
    invoke-virtual {v0, v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->setAccessibilityFocused(Z)V
    const/16 v1, 0x80
    goto :action
:unfocused
    const/16 v1, 0x40
:action
    invoke-virtual {v0, v1}, Landroid/view/accessibility/AccessibilityNodeInfo;->addAction(I)V
:done
    return-object v0
.end method

.method public findFocus(I)Landroid/view/accessibility/AccessibilityNodeInfo;
    .locals 1
    const/4 v0, 0x1
    if-ne p1, v0, :access
    iget v0, p0, Lorg/auilib/Access;->inputFocus:I
    goto :get
:access
    const/4 v0, 0x2
    if-ne p1, v0, :none
    iget v0, p0, Lorg/auilib/Access;->accessFocus:I
:get
    invoke-virtual {p0, v0}, Lorg/auilib/Access;->createAccessibilityNodeInfo(I)Landroid/view/accessibility/AccessibilityNodeInfo;
    move-result-object v0
    return-object v0
:none
    const/4 v0, 0x0
    return-object v0
.end method

.method public performAction(IILandroid/os/Bundle;)Z
    .locals 6
    if-lez p1, :no
    iget-object v0, p0, Lorg/auilib/Access;->nodes:Landroid/util/SparseArray;
    invoke-virtual {v0, p1}, Landroid/util/SparseArray;->get(I)Ljava/lang/Object;
    move-result-object v0
    if-eqz v0, :no
    iget v1, p0, Lorg/auilib/Access;->accessFocus:I
    const/16 v2, 0x40
    if-eq p2, v2, :access
    const/16 v2, 0x80
    if-eq p2, v2, :clear
    iget-object v1, p0, Lorg/auilib/Access;->actions:Landroid/util/SparseIntArray;
    invoke-virtual {v1, p1}, Landroid/util/SparseIntArray;->get(I)I
    move-result v3
    if-eqz v3, :no
    const/16 v2, 0x10
    if-eq p2, v2, :invoke
    iget v1, p0, Lorg/auilib/Access;->inputFocus:I
    const/4 v2, 0x1
    if-ne p2, v2, :blur
    if-eq v1, p1, :no
    goto :invoke
:blur
    const/4 v2, 0x2
    if-ne p2, v2, :no
    if-ne v1, p1, :no
:invoke
    iget-wide v0, p0, Lorg/auilib/Access;->activity:J
    invoke-static {v0, v1, p1, v3, p2}, Lorg/auilib/Access;->dispatch(JIII)Z
    move-result v0
    if-eqz v0, :no
    const/16 v1, 0x10
    if-ne p2, v1, :yes
    const/4 v1, 0x1
    invoke-direct {p0, p1, v1}, Lorg/auilib/Access;->emit(II)V
    goto :yes
:access
    if-eq v1, p1, :no
    iput p1, p0, Lorg/auilib/Access;->accessFocus:I
    if-eqz v1, :gained
    const v2, 0x10000
    invoke-direct {p0, v1, v2}, Lorg/auilib/Access;->emit(II)V
:gained
    const v2, 0x8000
    invoke-direct {p0, p1, v2}, Lorg/auilib/Access;->emit(II)V
    goto :yes
:clear
    if-ne v1, p1, :no
    const/4 v2, 0x0
    iput v2, p0, Lorg/auilib/Access;->accessFocus:I
    const v2, 0x10000
    invoke-direct {p0, p1, v2}, Lorg/auilib/Access;->emit(II)V
:yes
    const/4 v0, 0x1
    return v0
:no
    const/4 v0, 0x0
    return v0
.end method
