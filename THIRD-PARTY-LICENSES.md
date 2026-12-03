# Third-party software

hotrofi itself is under the MIT license, see [LICENSE](LICENSE).

**None of the software below is part of this repository.** Their licenses are kept here as an acknowledgment,
and so that they are present should rofi-calc or rofi ever be distributed together with hotrofi.

| Software | How hotrofi uses it | License |
|---|---|---|
| [rofi-calc](https://github.com/svenstaro/rofi-calc) v2.5.1 | `hotrofi install` downloads its source (commit `10b5e69efa95148a0d85e1c6c62e67c8289ee50c`) and builds it on the user's computer, unless the system has it | MIT, below |
| [rofi](https://github.com/davatorium/rofi) | a program of the system; `plugin/hotrofi.c` is built against its headers. `hotrofi build rofi` downloads its source (2.1.0, commit `bbd896bf4738427f01f878b0e1a647a32f34f659`), applies `patches/rofi/` and builds it on the user's computer | MIT, below |
| [libqalculate](https://github.com/Qalculate/libqalculate) (qalc) | a program of the system, run by rofi-calc | GPL, version 2 or later |
| GLib, cairo | libraries of the system, linked dynamically by the plugins | LGPL 2.1 or later; cairo: LGPL 2.1 or MPL 1.1 |

Only rofi-calc and rofi are covered by the texts below. Whoever distributes qalc, GLib, cairo, or a build of rofi
with the libraries it includes, has to follow their licenses as well; for qalc that means offering its source.

## rofi-calc

    MIT License

    Copyright (c) 2018 Sven-Hendrik Haase

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

## rofi

As of rofi 2.1.0:

    MIT/X11 License
    Modified  2013-2024 Qball Cow <qball@gmpclient.org>
    Copyright (c) 2012 Sean Pringle <sean.pringle@gmail.com>

    Permission is hereby granted, free of charge, to any person obtaining
    a copy of this software and associated documentation files (the
    "Software"), to deal in the Software without restriction, including
    without limitation the rights to use, copy, modify, merge, publish,
    distribute, sublicense, and/or sell copies of the Software, and to
    permit persons to whom the Software is furnished to do so, subject to
    the following conditions:

    The above copyright notice and this permission notice shall be
    included in all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
    OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
    IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
    CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
    TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
    SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
