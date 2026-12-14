// GameList - قائمة ألعاب بسيطة لبلايستيشن 3 (PSL1GHT + tiny3d + libfont)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sysmodule/sysmodule.h>
#include <sysutil/sysutil.h>
#include <sys/process.h>
#include <io/pad.h>
#include <tiny3d.h>
#include <libfont.h>

#define GAMES_DIR   "/dev_hdd0/GAMES"
#define MAX_GAMES   256
#define VISIBLE     14

static char games[MAX_GAMES][128];
static int  count = 0;

static void scan_games(void) {
    DIR *d = opendir(GAMES_DIR);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && count < MAX_GAMES) {
        if (e->d_name[0] == '.') continue;
        strncpy(games[count], e->d_name, 127);
        games[count][127] = 0;
        count++;
    }
    closedir(d);
}

// تشغيل اللعبة: يعمل مع المجلدات التي تحتوي PS3_GAME/USRDIR/EBOOT.BIN
static void launch(int i) {
    char path[512];
    snprintf(path, sizeof(path), GAMES_DIR "/%s/PS3_GAME/USRDIR/EBOOT.BIN", games[i]);
    struct stat st;
    if (stat(path, &st) != 0)
        snprintf(path, sizeof(path), GAMES_DIR "/%s/USRDIR/EBOOT.BIN", games[i]);
    sysProcessExitSpawn2(path, NULL, NULL, NULL, 0, 1001, SYS_PROCESS_SPAWN_STACK_SIZE_1M);
}

static void draw_text(float x, float y, u32 color, const char *s) {
    SetFontColor(color, 0x00000000);
    SetFontSize(24, 32);
    SetFontAutoCenter(0);
    DrawString(x, y, (char *)s);
}

static void sysutil_cb(u64 status, u64 param, void *usrdata) {
    if (status == SYSUTIL_EXIT_GAME) exit(0);
}

int main(void) {
    padInfo padinfo;
    padData paddata;
    int sel = 0, top = 0;

    tiny3d_Init(1024 * 1024);
    ioPadInit(7);
    sysUtilRegisterCallback(0, sysutil_cb, NULL);

    ResetFont();
    TINY3DSTEX = NULL;
    // الخط المدمج في libfont
    u32 *texture = (u32 *)tiny3d_AllocTexture(64 * 1024 * 1024);
    u32 *tex_ptr = texture;
    if (!texture) return 1;
    tex_ptr = (u32 *)AddFontFromBitmapArray((u8 *)font_default_data, (u8 *)tex_ptr, 32, 255, 32, 32, 2, BIT7_FIRST_PIXEL);
    (void)tex_ptr;

    scan_games();

    int prev_x = 0, prev_up = 0, prev_down = 0;
    while (1) {
        sysUtilCheckCallback();
        ioPadGetInfo(&padinfo);
        if (padinfo.status[0]) {
            ioPadGetData(0, &paddata);
            if (paddata.BTN_DOWN && !prev_down && sel < count - 1) sel++;
            if (paddata.BTN_UP   && !prev_up   && sel > 0)         sel--;
            if (paddata.BTN_CROSS && !prev_x && count > 0)         launch(sel);
            prev_down = paddata.BTN_DOWN;
            prev_up   = paddata.BTN_UP;
            prev_x    = paddata.BTN_CROSS;
        }
        if (sel < top) top = sel;
        if (sel >= top + VISIBLE) top = sel - VISIBLE + 1;

        tiny3d_Clear(0xff101020, TINY3D_CLEAR_ALL);
        tiny3d_AlphaTest(1, 0x10, TINY3D_ALPHA_FUNC_GEQUAL);
        tiny3d_BlendFunc(1, TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
                         TINY3D_BLEND_FUNC_DST_RGB_ONE_MINUS_SRC_ALPHA | TINY3D_BLEND_FUNC_DST_ALPHA_ZERO,
                         TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD);
        tiny3d_Project2D();

        draw_text(40, 20, 0xffffffff, "My Games  (X = Play)");
        if (count == 0) draw_text(40, 100, 0xffff8080, "No games found in " GAMES_DIR);
        for (int i = 0; i < VISIBLE && top + i < count; i++) {
            u32 col = (top + i == sel) ? 0xff00ff00 : 0xffcccccc;
            char line[160];
            snprintf(line, sizeof(line), "%s%s", (top + i == sel) ? "> " : "  ", games[top + i]);
            draw_text(40, 80 + i * 36, col, line);
        }
        tiny3d_Flip();
    }
    return 0;
}
