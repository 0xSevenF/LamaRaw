// Synthetic LibRaw identify tables for the importer golden fixture.
static const char CorpTable[] = {
    {LIBRAW_CAMERAMAKER_Canon, "Canon"},
    {LIBRAW_CAMERAMAKER_Fujifilm, "Fujifilm"},
    {LIBRAW_CAMERAMAKER_Olympus, "Olympus"},
};

static const libraw_custom_camera_t const_table[] = {
  { 786432, 1024, 768, 0, 0, 0, 0, 0, 0x94, 0, 0, "Canon", "PowerShot Fixture" },
};
