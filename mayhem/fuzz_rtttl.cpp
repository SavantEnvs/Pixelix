#include <string>
#include <stdint.h>
#include <Arduino.h>
#include <RTTTL.h>
#include "../test/common/TestBuzzerDrv.hpp"

/* Upper bound of player cycles per input; the player runs in real time, so a long melody
 * is simply cut off here (a bounded number of calls, not a timer). */
static const uint32_t MAX_PLAY_CALLS = 2000U;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* loadMelody() takes a C string: NUL-terminate a copy. */
    std::string melody(reinterpret_cast<const char*>(data), size);

    TestBuzzerDrv buzzerDrv;
    RTTTL         player(buzzerDrv);

    if (player.loadMelody(melody.c_str()))
    {
        for (uint32_t i = 0U; (i < MAX_PLAY_CALLS) && !player.isDone(); ++i)
        {
            player.play();
        }
        player.stop();
    }
    return 0;
}
