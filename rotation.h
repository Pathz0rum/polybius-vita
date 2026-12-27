// Game Rotation is entry 4 of dxmode.dat, copied into I26 by the game.
static int screenRotation;

static int settings(int save) {
    Byte data[3] = {reduced, wide, screenRotation};
    FILE *f = fopen(ROOT "options.bin", save ? "wb" : "rb");
    if (!f) return 0;
    size_t n = save ? fwrite(data,1,sizeof data,f) : fread(data,1,sizeof data,f);
    int ok = fclose(f)==0;
    if (!save && n>=2) {
        reduced=data[0]&1;
        wide=data[1]&1;
        // Old two-byte preferences keep their display options and start in Ship.
        screenRotation=(n==3 && data[2]==1);
    }
    return ok && (save ? n==3 : n>=2);
}

static void setRotation(int screen) {
    screenRotation=screen;
    I(26)=screen;
    if (arrays[13022].v && arrays[13022].n>4)
        arrays[13022].v[4]=screen;
    // In Ship mode the game skips the camera-roll instruction entirely.
    if (!screen) angles.z=0;
}

static void syncRotation(int save) {
    if (save) {
        // Respect Save Changes in the original Diagnostics menu.
        setRotation(arrays[13022].v[4]==1);
        settings(1);
    } else {
        setRotation(screenRotation);
    }
}
