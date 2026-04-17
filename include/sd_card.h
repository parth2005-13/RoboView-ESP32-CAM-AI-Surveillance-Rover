// sd_card.h

#ifndef SD_CARD_H
#define SD_CARD_H

#include <Arduino.h>

// Capture photo
bool capturePhotoToSD();

// Get count of saved photos
int getPhotoCount();

// Get last error string
const char* getLastError();

// Serve photo list as JSON
bool servePhotoList(void *req);

// Serve a single photo by number
bool servePhoto(void *req, int photoNum);

// Delete all photos
bool deleteAllPhotos();

#endif // SD_CARD_H
