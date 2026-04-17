#ifndef ML_PIPELINE_H
#define ML_PIPELINE_H

#include "esp_camera.h"

// ML detection struct
typedef struct {
    int x;
    int y;
    int width;
    int height;
    float value; // Confidence score
    char label[32];
} ml_detection_t;

// Max detections per frame
#define MAX_ML_DETECTIONS 5

// Globals
extern ml_detection_t latest_detections[MAX_ML_DETECTIONS];
extern int num_latest_detections;

// Run ML inference
bool run_machine_learning(camera_fb_t *fb);

#endif // ML_PIPELINE_H
