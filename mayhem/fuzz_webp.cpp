#include "fuzz_common.hpp"
#include <FS.h>
#include <WebpImgPlayer.h>
#include <YAGfxBitmap.h>

static const uint32_t PLAY_CALLS = 16U;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    ScratchFile file(data, size);
    if (!file.ok())
    {
        return -1;
    }

    FS                 fs;
    fs.begin("/"); /* scratch path is absolute; the host FS stub prefixes its root */
    WebpImgPlayer      player;
    YAGfxDynamicBitmap canvas;

    if (!canvas.create(32U, 8U))
    {
        return 0;
    }

    if (WebpImgPlayer::RET_OK == player.open(fs, file.path()))
    {
        for (uint32_t i = 0U; i < PLAY_CALLS; ++i)
        {
            player.play(canvas);
        }
        player.close();
    }
    return 0;
}
