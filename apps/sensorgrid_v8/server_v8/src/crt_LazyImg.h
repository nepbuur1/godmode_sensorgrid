// by Marius Versteegen, 2026
// Adds loading="lazy" to every <img> of an HTML text that passes through in pieces.

#pragma once

#include <stddef.h>

namespace crt
{
	// Why: the user manual (crt_SdStore.h, /manual/) is one HTML file with dozens of screenshots.
	// Without this a browser fetches them all at once when the page opens, and the server, which
	// handles one connection at a time, is busy for seconds: live measurements in another window
	// stand still. With loading="lazy" the browser fetches an image when it comes near the screen.
	// The HTML is exported from Markdown by the user and must be usable as it is, so the attribute
	// is added while the file is sent.
	//
	// The text is fed in pieces of any size (feed) and goes on to the sink unchanged, except that
	// ` loading="lazy"` follows every "<img" (any case). Nothing is held back: the insert comes
	// after the tag name, so a tag name that is split over two pieces needs no buffer.
	// No Arduino in this file: it is also compiled and tested on the pc.
	class LazyImgFilter
	{
	public:
		typedef void (*Sink)(const char* data, size_t len, void* ctx);

		LazyImgFilter(Sink sink, void* ctx) : sink(sink), ctx(ctx), matched(0)
		{
		}

		void feed(const char* data, size_t len)
		{
			size_t runStart = 0;   // first byte of this piece that has not gone to the sink yet
			for (size_t i = 0; i < len; i++)
			{
				char c = data[i];
				if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
				if (c == TAG[matched])
				{
					matched++;
					if (matched == TAG_LEN)
					{
						sink(data + runStart, i + 1 - runStart, ctx);
						sink(INSERT, INSERT_LEN, ctx);
						runStart = i + 1;
						matched = 0;
					}
				}
				else
				{
					matched = (c == TAG[0]) ? 1 : 0;
				}
			}
			if (runStart < len) sink(data + runStart, len - runStart, ctx);
		}

	private:
		static constexpr const char* TAG = "<img";
		static const size_t TAG_LEN = 4;
		static constexpr const char* INSERT = " loading=\"lazy\"";
		static const size_t INSERT_LEN = 15;

		Sink sink;
		void* ctx;
		size_t matched;   // how many characters of TAG the text ends with so far
	};

} // end namespace crt
