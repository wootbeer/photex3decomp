/* qsort as Microsoft's MSVCRT20.DLL does it: which of two equal elements comes first depends on the way it is done. */

typedef int COMPARE(const void *, const void *);

static void swap(char *a, char *b, unsigned width)
{
    char c;

    if (a != b)
        while (width--) {
            c = *a;
            *a++ = *b;
            *b++ = c;
        }
}

static void sortFew(char *low, char *high, unsigned width, COMPARE *compare)
{
    char *p, *most;

    for (; high > low; high -= width) {
        most = low;
        for (p = low + width; p <= high; p += width)
            if (compare(p, most) > 0)
                most = p;
        swap(most, high, width);
    }
}

void __cdecl qsort(void *base, unsigned count, unsigned width, COMPARE *compare)
{
    char *low = base, *high, *up, *down, *lows[30], *highs[30];
    unsigned size;
    int depth = 0;

    if (count < 2 || !width)
        return;
    high = low + width * (count - 1);
    for (;;) {
        size = (high - low) / width + 1;
        if (size <= 8)
            sortFew(low, high, width, compare);
        else {
            swap(low + size / 2 * width, low, width);
            up = low;
            down = high + width;
            for (;;) {
                do
                    up += width;
                while (up <= high && compare(up, low) <= 0);
                do
                    down -= width;
                while (down > low && compare(down, low) >= 0);
                if (down < up)
                    break;
                swap(up, down, width);
            }
            swap(low, down, width);
            /* the smaller part first */
            if (down - 1 - low >= high - up) {
                if (low + width < down) {
                    lows[depth] = low;
                    highs[depth++] = down - width;
                }
                if (up < high) {
                    low = up;
                    continue;
                }
            } else {
                if (up < high) {
                    lows[depth] = up;
                    highs[depth++] = high;
                }
                if (low + width < down) {
                    high = down - width;
                    continue;
                }
            }
        }
        if (--depth < 0)
            return;
        low = lows[depth];
        high = highs[depth];
    }
}
