/* Table order is also the order of the scripted destination sessions. */
enum DragCase {
    DRAG_NONE, DRAG_DISABLED, DRAG_IMAGE, DRAG_LEAVE, DRAG_FILES,
    DRAG_UTF8, DRAG_PLAIN, DRAG_INVALID, DRAG_LARGE, DRAG_REVOKE,
    DRAG_SOURCE_CANCEL, DRAG_SOURCE_COPY, DRAG_REMOVED
};
#define URI_LIST "file:///tmp/%E6%96%87%E4%BB%B6.txt\r\nfile:///tmp/second%20file.txt\r\n"
#define UTF8_TEXT "外部拖入🙂"
#define PLAIN_TEXT "plain payload"
