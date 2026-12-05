# Font source
The build-time Hangul bitmap table is generated from GNU Unifont 16.0.04.
Copyright and attribution: GNU Unifont project and its contributors (including Roman Czyborra and Paul Hardy); refer to the upstream distribution for the complete notices.
Font source: https://unifoundry.com/pub/unifont/unifont-16.0.04/font-builds/unifont-16.0.04.hex.gz
Source distribution and license: https://ftp.gnu.org/gnu/unifont/unifont-16.0.04/
License: GNU GPL version 2 or later with the GNU font embedding exception (also available under SIL OFL 1.1 upstream). This project uses the GPL option. The generation script extracts the Korean glyphs without redrawing them. Preserve this notice and the upstream copyright and license files when redistributing a binary; the upstream source and the generation script are needed to reproduce it.
The generated header is ignored by git. Run python3 scripts/generate_hangul_font.py [optional local .hex or .hex.gz source] before the normal make if building offline. No Nintendo font assets are redistributed.
