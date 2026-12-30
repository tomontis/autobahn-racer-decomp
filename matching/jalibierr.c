/* Matching decompilation: ALIBI's libjpeg error manager (orig 0x4410E0-0x4411DF), in place of the library's own: no
 * message text, and a fatal error frees the compressor or decompressor and longjmps to one global buffer the callers
 * setjmp on. Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Written from the
 * disassembly; the structures are matching/jpegint.h. */
#include <setjmp.h>
#include "jpegint.h"

jmp_buf jpeg_alibi_jmp;  /* orig 0x5D4800 */

/* orig 0x476B78: the message table without any text (two null pointers) */
const char *const jpeg_std_message_table[] = { NULL, NULL };

/* orig 0x4410E0: the buffer error_exit longjmps to */
int *jpeg_alibi_jmpbuf(void)
{
    return jpeg_alibi_jmp;
}

/* orig 0x441140: everything freed, then longjmp(buffer, -1) */
static void error_exit(j_common_ptr cinfo)
{
    jpeg_destroy(cinfo);
    longjmp(jpeg_alibi_jmp, -1);
}

/* orig 0x441160: messages are never shown */
static void output_message(j_common_ptr cinfo)
{
}

/* orig 0x441170: a warning (level < 0) shown when it is the first or the trace level is 3 or more, and counted;
 * a trace message shown up to the trace level */
static void emit_message(j_common_ptr cinfo, int msg_level)
{
    struct jpeg_error_mgr *err = cinfo->err;

    if (msg_level < 0) {
        if (err->num_warnings == 0 || err->trace_level >= 3)
            (*err->output_message)(cinfo);
        err->num_warnings++;
    } else {
        if (err->trace_level >= msg_level)
            (*err->output_message)(cinfo);
    }
}

/* orig 0x4411B0: no message text in this build */
static void format_message(j_common_ptr cinfo, char *buffer)
{
}

/* orig 0x4411C0 */
static void reset_error_mgr(j_common_ptr cinfo)
{
    cinfo->err->num_warnings = 0;
    cinfo->err->msg_code = 0;
}

/* orig 0x4410F0: the methods and an empty state */
struct jpeg_error_mgr *jpeg_std_error(struct jpeg_error_mgr *err)
{
    err->error_exit = error_exit;
    err->emit_message = emit_message;
    err->output_message = output_message;
    err->format_message = format_message;
    err->reset_error_mgr = reset_error_mgr;
    err->trace_level = 0;
    err->num_warnings = 0;
    err->msg_code = 0;
    err->jpeg_message_table = jpeg_std_message_table;
    err->last_jpeg_message = (int)JMSG_LASTMSGCODE - 1;
    err->addon_message_table = NULL;
    err->first_addon_message = 0;
    err->last_addon_message = 0;
    return err;
}
