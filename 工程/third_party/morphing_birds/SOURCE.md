# Wing timing

Lydia France, [Morphing Birds](https://github.com/LydiaFrance/morphing_birds/tree/21748ed5fe25a490dea5fca603f6e236d0a79d08), MIT.

The game uses timing measurements from the [pigeon example](https://github.com/LydiaFrance/morphing_birds/blob/21748ed5fe25a490dea5fca603f6e236d0a79d08/data/FullPigeons.csv). No example source code, marker data or bird model is distributed. The MIT license is retained here for attribution. The measurements can be repeated with the [project archive](https://github.com/LydiaFrance/morphing_birds/archive/21748ed5fe25a490dea5fca603f6e236d0a79d08.zip) and `tools/wingstudy.py`.

We measure left-wing marker tilt and sweep before the gust, align on successive maxima in the wrist trailing marker, and take median Fourier coefficients for 20 complete cycles. The right wrist leading marker has a very different vertical range, so we omit that side. The game uses reduced amplitudes and an independent beat frequency. These are original stylised gliding birds and are not presented as measurements of gull flight.
