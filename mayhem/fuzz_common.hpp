/* Shared helper for the file-input harnesses: the Pixelix loaders read through the
 * Arduino FS API, so the fuzz bytes are written to a scratch file first. */
#ifndef MAYHEM_FUZZ_COMMON_HPP
#define MAYHEM_FUZZ_COMMON_HPP

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <string>

class ScratchFile
{
public:
    ScratchFile(const uint8_t* data, size_t size) : m_path()
    {
        const char* dir = getenv("TMPDIR");
        std::string tmpl = std::string((nullptr != dir) ? dir : "/tmp") + "/pixelix-fuzz-XXXXXX";
        int         fd   = mkstemp(&tmpl[0]);

        if (0 <= fd)
        {
            size_t done = 0U;
            while (done < size)
            {
                ssize_t n = write(fd, data + done, size - done);
                if (0 >= n)
                {
                    break;
                }
                done += static_cast<size_t>(n);
            }
            close(fd);
            m_path = tmpl;
        }
    }

    ~ScratchFile()
    {
        if (!m_path.empty())
        {
            unlink(m_path.c_str());
        }
    }

    bool        ok() const { return !m_path.empty(); }
    const char* path() const { return m_path.c_str(); }

private:
    std::string m_path;
};

#endif
