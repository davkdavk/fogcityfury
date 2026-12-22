# The website

The game's front page, as plain files: `index.html`, `style.css`, `site.js`, `img/`, `fonts/`. No build step, and nothing
is fetched from other sites. The download signs link to the newest GitHub release, so they need no change per release;
the version in the line under the picture and the "New in" section do.

To put it up (Apache, for thadav.com/fcf): copy everything in this folder into the site's `fcf/` folder, for example

    rsync -av --exclude README.md site/ /var/www/html/fcf/

It leaves `fcf/play/` (the browser game, docs/WEB.md) and the lobby proxy alone. Leave out `--delete`, or it removes `play/`.

The pictures are from the game itself (`--shot`, `--noui`). The district shapes are the real roads. Type: Barlow, SIL Open
Font License 1.1 (`fonts/OFL.txt`).
