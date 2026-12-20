// Surface-role ladder matching DMS Theme.qml / DCommon Tonal.js: on light
// surfaces the card is the lighter of surface/container-low and host, chip
// and nested chip are tone-dropped below it in HCT space.
.import "Hct.js" as Hct

var LIGHT_SURFACE_TONE = 50;
var LIGHT_HOST_DROP = 11;
var LIGHT_CHIP_DROP = 6;
var LIGHT_NESTED_DROP = 10.5;

function isLight(color) {
    return Hct.toHct(color).tone >= LIGHT_SURFACE_TONE;
}

function lighterOf(first, second) {
    return Hct.toHct(second).tone > Hct.toHct(first).tone ? second : first;
}

function dropTone(color, drop) {
    const source = Hct.toHct(color);
    return Hct.fromHct(source.hue, source.chroma,
                       Math.max(0, source.tone - drop));
}

function surfaceLadder(surface, low, container, high, highest) {
    if (!isLight(surface))
        return { host: surface, card: container, chip: high, nested: highest };
    const card = lighterOf(surface, low);
    return {
        host: dropTone(card, LIGHT_HOST_DROP),
        card: card,
        chip: dropTone(card, LIGHT_CHIP_DROP),
        nested: dropTone(card, LIGHT_NESTED_DROP)
    };
}
