/* Public LP64 NDK layout. tests/android/abi.c checks these against the SDK. */
.equ ACT_CALLBACKS, 0
.equ ACT_INSTANCE, 56
.equ APP_DATA, 0
.equ APP_WINDOW, 8
.equ APP_QUEUE, 16
.equ APP_RESUMED, 24
.equ APP_DRAWING, 28
.equ APP_TOUCHING, 32
.equ APP_BYTES, 40

.equ EV_CREATE, 1
.equ EV_START, 2
.equ EV_RESUME, 3
.equ EV_SAVE, 4
.equ EV_PAUSE, 5
.equ EV_STOP, 6
.equ EV_DESTROY, 7
.equ EV_FOCUS, 8
.equ EV_BLUR, 9
.equ EV_WINDOW, 10
.equ EV_WINDOW_LOST, 11
.equ EV_DRAW, 12
.equ EV_CONTENT, 13
.equ EV_CONFIG, 14
.equ EV_LOW_MEMORY, 15
.equ EV_TOUCH, 16
.equ EV_BACK, 17
.equ TOUCH_DOWN, 1
.equ TOUCH_MOVE, 2
.equ TOUCH_UP, 3
.equ TOUCH_CANCEL_ALL, 5

/* x19 = activity, x20 = backend instance. All application state is per
 * activity, including when the system overlaps recreation of two instances. */
.macro act_enter
    stp x19, x20, [sp, -32]!
    stp x21, x30, [sp, 16]
    mov x19, x0
    ldr x20, [x19, ACT_INSTANCE]
.endm
.macro act_leave
    ldp x21, x30, [sp, 16]
    ldp x19, x20, [sp], 32
    ret
.endm
.macro notify kind
    mov x0, x19
    mov w1, \kind
    bl .Lempty
.endm
