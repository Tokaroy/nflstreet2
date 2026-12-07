/* Player rendering defaults: body-part tags and their indices and values,
   followed by colour and scalar presets, and an unreferenced zero-initialized
   block. */

struct PlayerRenderPartDefault {
    const char *mpName;
    int mPartIndex;
    float mValue;
};

struct PlayerRenderColorDefault {
    unsigned int mColor;
    float mValue;
    int mUnknown8;
};

static PlayerRenderPartDefault _PlayerRenderDefaults_aParts[] = {
    { "HAIR", 4, 1.0f },
    { "HEAD", 5, 1.0f },
    { "FACIALHAIR", 6, 1.0f },
    { "TORSO", 9, 1.0f },
    { "SHOULDERPAD", 10, 1.0f },
    { "BICEP", 11, 1.0f },
    { "BICEPSWEATBAND", 12, 1.0f },
    { "ELBOW", 13, 1.0f },
    { "FOREARM", 14, 1.0f },
    { "WRIST", 15, 1.0f },
    { "LEFTHAND", 16, 1.0f },
    { "RIGHTHAND", 17, 1.0f },
    { "THIGH", 18, 1.0f },
    { "KNEE", 19, 1.0f },
    { "UPPERSHIN", 20, 1.0f },
    { "LOWERSHIN", 21, 1.0f },
    { "SHOE", 22, 1.0f },
    { "DECALFRONT", 23, 1.0f },
    { "DECALBACK", 24, 1.0f },
    { "DECALHAT", 2, 1.0f },
    { "HATLDCL", 3, 1.0f },
};

static PlayerRenderColorDefault _PlayerRenderDefaults_aColors[] = {
    { 0x000000, 1.0f, 0 },
    { 0x444444, 2.0f, 0 },
    { 0xFFFFFF, 6.0f, 0 },
    { 0xFFFFFF, 4.0f, 0 },
    { 0xFFFFFF, 10.0f, 0 },
    { 0xAAAAAA, 3.0f, 0 },
    { 0x888888, 3.0f, 0 },
    { 0x888888, 4.0f, 0 },
};

static int _PlayerRenderDefaults_aiValues[] = { 5, 5, 5, 5, 6, 6, 6, 6 };

extern const float _PlayerRenderDefaults_afValues[4] = { 1.0f, 0.5f, 0.0f, 1.0f };

static unsigned int _PlayerRenderDefaults_auPlayerParts[14][32];
