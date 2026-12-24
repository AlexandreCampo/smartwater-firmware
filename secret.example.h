// Keys of the LoRaWAN network. Copy this file to secret.h and fill it in.
// secret.h is ignored by git. Never publish it.

// application (join) identifier, least significant byte first
static const u1_t APPEUI[8] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

// one identifier per buoy, least significant byte first; buoy 1 uses the first line (command "id" of the menu)
static const u1_t DEVEUIS[][8] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
};

// application key, most significant byte first
static const u1_t APPKEY[16] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

extern ARobot ar;

void os_getArtEui (u1_t* buf) { memcpy_P(buf, APPEUI, 8); }
void os_getDevEui (u1_t* buf) { memcpy_P(buf, DEVEUIS[ar.getId() - 1], 8); }
void os_getDevKey (u1_t* buf) { memcpy_P(buf, APPKEY, 16); }
