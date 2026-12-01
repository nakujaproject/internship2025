# Base-Station Map

This repository-local directory is no longer the required map location.

The map is currently stored outside the repository:

```text
/home/ncmutua/Documents/maps/kenya.mbtiles
```

During startup, `start_basestation.py` asks for the map directory. It defaults to
`~/Documents/maps` and can also use `N4_MAP_DIR` and `N4_MAP_FILE`.
