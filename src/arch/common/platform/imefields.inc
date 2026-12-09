/* Byte offsets relative to window + IME (120 bytes). STATE is a private
 * AuiImeState copy, including ownership of its bounded surrounding text. */
.equ MANAGER,0
.equ INPUT,8
.equ MANAGER_ID,16
.equ ENTERED,20
.equ ENABLED,24
.equ COUNT,28
.equ HOLD,32
.equ DIRTY,36
.equ STATE,40
.equ FIELD,72
.equ FLAGS,76
.equ COMMIT,80
.equ PREEDIT,88
.equ CUR_BEGIN,96
.equ CUR_END,100
.equ DELETE,104
.equ MIN_SERIAL,112
.equ INVALID_BATCH,116
.section .data.rel.ro,"aw"
.balign 8
.Llistener: .quad .Lenter,.LsurfaceLeave,.Lpreedit,.Lcommit,.Ldelete,.Ldone
.text
