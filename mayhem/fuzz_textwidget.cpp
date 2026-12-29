#include <stdint.h>
#include <Arduino.h>
#include <TWTokenizer.h>
#include <TWAbstractSyntaxTree.h>
#include <TextWidget.h>
#include <YAGfxBitmap.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    String formatted(std::string(reinterpret_cast<const char*>(data), size).c_str());

    /* Tokenizer on its own. */
    {
        TWTokenizer          tokenizer;
        TWAbstractSyntaxTree ast;

        tokenizer.parse(ast, formatted);
    }

    /* And the whole widget: markup -> layout -> paint. */
    {
        YAGfxDynamicBitmap canvas;
        TextWidget         widget(32U, 8U, 0, 0);

        if (canvas.create(32U, 8U))
        {
            widget.setFormatStr(formatted);
            widget.update(canvas);
            widget.update(canvas);
        }
    }
    return 0;
}
