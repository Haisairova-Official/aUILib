.class public final Lorg/auilib/TreeActivity;
.super Landroid/app/NativeActivity;

# No application pointer crosses activity recreation. A request code belongs
# to a single launch. A late result from a cancelled request is ignored.
.field public request:I
.field public serial:I
.field public state:I
.field public flags:I
.field public uri:Landroid/net/Uri;

.method public constructor <init>()V
    .locals 0
    invoke-direct {p0}, Landroid/app/NativeActivity;-><init>()V
    return-void
.end method

.method protected onCreate(Landroid/os/Bundle;)V
    .locals 2
    if-eqz p1, :start
    const-string v0, "aui.request"
    invoke-virtual {p1, v0}, Landroid/os/Bundle;->getInt(Ljava/lang/String;)I
    move-result v1
    iput v1, p0, Lorg/auilib/TreeActivity;->request:I
    const-string v0, "aui.serial"
    invoke-virtual {p1, v0}, Landroid/os/Bundle;->getInt(Ljava/lang/String;)I
    move-result v1
    iput v1, p0, Lorg/auilib/TreeActivity;->serial:I
    const-string v0, "aui.flags"
    invoke-virtual {p1, v0}, Landroid/os/Bundle;->getInt(Ljava/lang/String;)I
    move-result v1
    iput v1, p0, Lorg/auilib/TreeActivity;->flags:I
    const-string v0, "aui.state"
    invoke-virtual {p1, v0}, Landroid/os/Bundle;->getInt(Ljava/lang/String;)I
    move-result v1
    iput v1, p0, Lorg/auilib/TreeActivity;->state:I
    const-string v0, "aui.uri"
    invoke-virtual {p1, v0}, Landroid/os/Bundle;->getParcelable(Ljava/lang/String;)Landroid/os/Parcelable;
    move-result-object v1
    check-cast v1, Landroid/net/Uri;
    iput-object v1, p0, Lorg/auilib/TreeActivity;->uri:Landroid/net/Uri;
:start
    invoke-super {p0, p1}, Landroid/app/NativeActivity;->onCreate(Landroid/os/Bundle;)V
    return-void
.end method

.method protected onSaveInstanceState(Landroid/os/Bundle;)V
    .locals 2
    invoke-super {p0, p1}, Landroid/app/NativeActivity;->onSaveInstanceState(Landroid/os/Bundle;)V
    const-string v0, "aui.request"
    iget v1, p0, Lorg/auilib/TreeActivity;->request:I
    invoke-virtual {p1, v0, v1}, Landroid/os/Bundle;->putInt(Ljava/lang/String;I)V
    const-string v0, "aui.serial"
    iget v1, p0, Lorg/auilib/TreeActivity;->serial:I
    invoke-virtual {p1, v0, v1}, Landroid/os/Bundle;->putInt(Ljava/lang/String;I)V
    const-string v0, "aui.flags"
    iget v1, p0, Lorg/auilib/TreeActivity;->flags:I
    invoke-virtual {p1, v0, v1}, Landroid/os/Bundle;->putInt(Ljava/lang/String;I)V
    const-string v0, "aui.state"
    iget v1, p0, Lorg/auilib/TreeActivity;->state:I
    invoke-virtual {p1, v0, v1}, Landroid/os/Bundle;->putInt(Ljava/lang/String;I)V
    const-string v0, "aui.uri"
    iget-object v1, p0, Lorg/auilib/TreeActivity;->uri:Landroid/net/Uri;
    invoke-virtual {p1, v0, v1}, Landroid/os/Bundle;->putParcelable(Ljava/lang/String;Landroid/os/Parcelable;)V
    return-void
.end method

.method protected onActivityResult(IILandroid/content/Intent;)V
    .locals 4
    iget v0, p0, Lorg/auilib/TreeActivity;->request:I
    if-eqz v0, :other
    if-ne v0, p1, :other
    const/4 v0, 0x0
    iput v0, p0, Lorg/auilib/TreeActivity;->request:I
    const/4 v1, 0x3
    if-eqz p2, :end
    const/4 v1, -0x1
    if-ne p2, v1, :end
    if-eqz p3, :end
    invoke-virtual {p3}, Landroid/content/Intent;->getData()Landroid/net/Uri;
    move-result-object v2
    if-eqz v2, :end
    invoke-static {v2}, Landroid/provider/DocumentsContract;->isTreeUri(Landroid/net/Uri;)Z
    move-result v3
    if-eqz v3, :end
    invoke-virtual {v2}, Landroid/net/Uri;->getScheme()Ljava/lang/String;
    move-result-object v3
    const-string v0, "content"
    invoke-virtual {v0, v3}, Ljava/lang/String;->equals(Ljava/lang/Object;)Z
    move-result v0
    if-eqz v0, :end
    invoke-virtual {p3}, Landroid/content/Intent;->getFlags()I
    move-result v0
    iget v3, p0, Lorg/auilib/TreeActivity;->flags:I
    or-int/lit8 v3, v3, 0x40
    and-int/2addr v0, v3
    and-int/lit8 v3, v0, 0x3
    if-eqz v3, :end
    iput v0, p0, Lorg/auilib/TreeActivity;->flags:I
    iput-object v2, p0, Lorg/auilib/TreeActivity;->uri:Landroid/net/Uri;
    const/4 v1, 0x2
:end
    iput v1, p0, Lorg/auilib/TreeActivity;->state:I
    return-void
:other
    invoke-super {p0, p1, p2, p3}, Landroid/app/NativeActivity;->onActivityResult(IILandroid/content/Intent;)V
    return-void
.end method
