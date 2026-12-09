/* Native assistive-technology client, also driving the QEMU server cases. */
#include <atspi/atspi.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int focus_in, focus_out, text_change, progress_change;
static void event(AtspiEvent *e, void *user) {
    (void)user;
    if (!strcmp(e->type,"object:state-changed:focused")) {
        if (e->detail1) focus_in++; else focus_out++;
    }
    if (!strncmp(e->type,"object:text-changed:",20)) text_change++;
    if (!strcmp(e->type,"object:property-change:accessible-value")) progress_change++;
    g_boxed_free(ATSPI_TYPE_EVENT,e);
}
static void equals(char *value,const char *expected) {
    assert(value && !strcmp(value,expected));
    g_free(value);
}
static AtspiAccessible *child(AtspiAccessible *p,int i,AtspiRole role,const char *name) {
    AtspiAccessible *a=atspi_accessible_get_child_at_index(p,i,NULL);
    assert(a && atspi_accessible_get_role(a,NULL)==role);
    equals(atspi_accessible_get_name(a,NULL),name);
    return a;
}
int main(void) {
    assert(!atspi_init());
    AtspiAccessible *desk=atspi_get_desktop(0);
    assert(desk && atspi_accessible_get_child_count(desk,NULL)==1);
    AtspiAccessible *app=child(desk,0,ATSPI_ROLE_APPLICATION,"aUILib AT-SPI");
    assert(atspi_accessible_get_child_count(app,NULL)==6);
    equals(atspi_accessible_get_toolkit_name(app,NULL),"aUILib");
    AtspiAccessible *field=child(app,0,ATSPI_ROLE_ENTRY,"路径");
    AtspiAccessible *button=child(app,1,ATSPI_ROLE_PUSH_BUTTON,"开始");
    AtspiAccessible *progress=child(app,2,ATSPI_ROLE_PROGRESS_BAR,"进度");
    AtspiAccessible *password=child(app,3,ATSPI_ROLE_PASSWORD_TEXT,"密码");
    AtspiAccessible *off=child(app,4,ATSPI_ROLE_TOGGLE_BUTTON,"禁用");
    AtspiAccessible *list=child(app,5,ATSPI_ROLE_LIST,"文件");
    AtspiAccessible *item=child(list,1,ATSPI_ROLE_LIST_ITEM,"乙");
    assert(atspi_accessible_get_index_in_parent(item,NULL)==1);
    assert(atspi_accessible_get_parent(item,NULL)==list);
    AtspiRect *bounds=atspi_component_get_extents(atspi_accessible_get_component_iface(item),
                                                  ATSPI_COORD_TYPE_PARENT,NULL);
    assert(bounds && bounds->x==3 && bounds->y==45 && bounds->width==150 && bounds->height==40);
    g_free(bounds);
    assert(!atspi_accessible_get_text_iface(password));
    assert(!atspi_accessible_get_editable_text_iface(password));
    assert(!atspi_accessible_get_value_iface(password));
    assert(!atspi_action_do_action(atspi_accessible_get_action_iface(off),0,NULL));
    AtspiText *text=atspi_accessible_get_text_iface(field);
    AtspiEditableText *edit=atspi_accessible_get_editable_text_iface(field);
    AtspiAction *action=atspi_accessible_get_action_iface(button);
    AtspiValue *value=atspi_accessible_get_value_iface(progress);
    assert(text && edit && action && value);
    assert(atspi_value_get_minimum_value(value,NULL)==0);
    assert(atspi_value_get_maximum_value(value,NULL)==1000);
    assert(atspi_value_get_current_value(value,NULL)==250);
    equals(atspi_value_get_text(value,NULL),"25%");
    assert(atspi_text_get_character_count(text,NULL)==3);
    assert(atspi_text_get_caret_offset(text,NULL)==3);
    assert(atspi_text_get_character_at_offset(text,2,NULL)==0x1f642);
    for (int offset=0; offset<=3; offset++) {
        int begin=-1, end=-1;
        GHashTable *attrs=atspi_text_get_attribute_run(text,offset,offset%2,&begin,&end,NULL);
        assert(attrs && !g_hash_table_size(attrs) && begin==0 && end==3);
        g_hash_table_unref(attrs);
    }
    assert(atspi_text_get_n_selections(text,NULL)==1);
    AtspiRange *range=atspi_text_get_selection(text,0,NULL);
    assert(range && range->start_offset==1 && range->end_offset==3);
    g_free(range);
    equals(atspi_text_get_text(text,1,-1,NULL),"A🙂");
    AtspiTextRange *unit=atspi_text_get_string_at_offset(text,2,ATSPI_TEXT_GRANULARITY_CHAR,NULL);
    assert(unit && unit->start_offset==2 && unit->end_offset==3 && !strcmp(unit->content,"🙂"));
    g_boxed_free(ATSPI_TYPE_TEXT_RANGE,unit);
    unit=atspi_text_get_string_at_offset(text,1,ATSPI_TEXT_GRANULARITY_LINE,NULL);
    assert(unit && unit->start_offset==0 && unit->end_offset==3 && !strcmp(unit->content,"茶A🙂"));
    g_boxed_free(ATSPI_TYPE_TEXT_RANGE,unit);
    AtspiEventListener *listener=atspi_event_listener_new(event,NULL,NULL);
    assert(atspi_event_listener_register(listener,"object:state-changed:focused",NULL));
    assert(atspi_event_listener_register(listener,"object:text-changed",NULL));
    assert(atspi_event_listener_register(listener,"object:property-change:accessible-value",NULL));
    assert(atspi_component_grab_focus(atspi_accessible_get_component_iface(field),NULL));
    assert(atspi_component_grab_focus(atspi_accessible_get_component_iface(field),NULL));
    assert(atspi_state_set_contains(atspi_accessible_get_state_set(field),ATSPI_STATE_FOCUSED));
    assert(atspi_editable_text_set_text_contents(edit,"中文🚋",NULL));
    assert(atspi_editable_text_insert_text(edit,1,"九尾",3,NULL));
    equals(atspi_text_get_text(text,0,-1,NULL),"中九文🚋");
    assert(!atspi_editable_text_insert_text(edit,1,"九",2,NULL));
    assert(!atspi_editable_text_delete_text(edit,0,99,NULL));
    assert(atspi_editable_text_delete_text(edit,1,2,NULL));
    equals(atspi_text_get_text(text,0,-1,NULL),"中文🚋");
    assert(!atspi_text_set_caret_offset(text,-1,NULL));
    assert(atspi_text_set_caret_offset(text,2,NULL));
    assert(atspi_text_get_caret_offset(text,NULL)==2);
    assert(atspi_text_add_selection(text,0,2,NULL));
    assert(atspi_text_set_selection(text,0,1,3,NULL));
    assert(atspi_text_remove_selection(text,0,NULL));
    assert(atspi_text_get_n_selections(text,NULL)==0);
    assert(atspi_component_grab_focus(atspi_accessible_get_component_iface(button),NULL));
    assert(atspi_action_get_n_actions(action,NULL)==1);
    equals(atspi_action_get_action_name(action,0,NULL),"click");
    assert(!atspi_action_do_action(action,1,NULL));
    assert(atspi_action_do_action(action,0,NULL));
    assert(atspi_value_get_current_value(value,NULL)==770);
    equals(atspi_value_get_text(value,NULL),"77%");
    for (int i=0;i<100;i++) {
        while (g_main_context_iteration(NULL,FALSE)) {}
        usleep(1000);
    }
    printf("libatspi tree + nested bounds, password, UTF-8 edit, activate, progress 25%% -> 77%%; "
           "events focus +%d/-%d, text %d, progress %d\n",focus_in,focus_out,text_change,progress_change);
    fflush(stdout);
    assert(focus_in==2 && focus_out==1 && text_change==6 && progress_change==1);
    assert(atspi_editable_text_set_text_contents(edit,"!stop",NULL));
    atspi_exit();
    return 0;
}
