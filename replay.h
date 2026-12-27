static int playlevel(int i) {

    key[6] = i == 45;
    key[57] = i == 62;
    if (pc == 2944) {
        if (I(81) >= 2) {
            printf("Level %d via controls at tick %d score %d\n", I(81), i, I(52) * 100);
            return 1;
        }
        int *poly = arrays[13003].v;
        int number = poly[2], radius = poly[4], advance = (155 - radius + 14) / 15;
        int angle = 180 - poly[5] - poly[6] * advance;
        int err = (angle - I(58) + 900) % 360 - 180;
        int match = number > 0 && (I(75) % 10 == number || I(75) / 10 == number || I(75) % number == 0);
        if (match && poly[1] == 1) {
            if (abs(err) > 1)
                key[err < 0 ? 30 : 32] = 1;
            if (abs(err) < 5 && radius >= 20 && radius < 140)
                key[57] = 1;
        } else
            key[30] = 1;
    }

    return 0;
}
