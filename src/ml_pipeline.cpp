#include "ml_pipeline.h"
#include <ov2640-object_detection_inferencing.h>
#include "img_converters.h"
#include "Arduino.h"

ml_detection_t latest_detections[MAX_ML_DETECTIONS];
int num_latest_detections = 0;

static float *ml_features = NULL;

static void init_ml_buffer() {
    if (!ml_features) {
        // Allocate in PSRAM
        ml_features = (float *)heap_caps_malloc(EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE * sizeof(float), MALLOC_CAP_SPIRAM);
    }
}

// Edge Impulse signal callback wrapper
static int raw_feature_get_data(size_t offset, size_t length, float *out_ptr) {
    memcpy(out_ptr, ml_features + offset, length * sizeof(float));
    return 0;
}

static bool process_image(camera_fb_t *fb) {
    if (!fb) return false;
    
    // Intermediate buffer
    size_t out_len = fb->width * fb->height * 3;
    uint8_t *rgb888_buf = (uint8_t *)heap_caps_malloc(out_len, MALLOC_CAP_SPIRAM);
    if (!rgb888_buf) {
        Serial.println("ML: Failed to allocate RGB buffer in PSRAM");
        return false;
    }
    
    bool converted = fmt2rgb888(fb->buf, fb->len, fb->format, rgb888_buf);
    if (!converted) {
        Serial.println("ML: JPEG to RGB Conversion failed");
        heap_caps_free(rgb888_buf);
        return false;
    }
    
    // Resize & Crop logic: map original image to Edge Impulse target size (e.g., 96x96)
    int target_w = EI_CLASSIFIER_INPUT_WIDTH;
    int target_h = EI_CLASSIFIER_INPUT_HEIGHT;
    
    // Crop center square
    int crop_size = (fb->width < fb->height) ? fb->width : fb->height;
    int crop_x = (fb->width - crop_size) / 2;
    int crop_y = (fb->height - crop_size) / 2;
    
    int ix = 0;
    for (int y = 0; y < target_h; y++) {
        for (int x = 0; x < target_w; x++) {
            // Nearest neighbor downsampling mapped back to original crop
            int orig_x = crop_x + (x * crop_size) / target_w;
            int orig_y = crop_y + (y * crop_size) / target_h;
            
            // RGB arrays are ordered R, G, B
            int orig_idx = (orig_y * fb->width + orig_x) * 3;
            
            uint8_t r = rgb888_buf[orig_idx + 0]; 
            uint8_t g = rgb888_buf[orig_idx + 1];
            uint8_t b = rgb888_buf[orig_idx + 2];
            
            // Map color values
            uint32_t pixel = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
            ml_features[ix++] = (float)pixel;
        }
    }
    
    heap_caps_free(rgb888_buf);
    return true;
}

bool run_machine_learning(camera_fb_t *fb) {
    init_ml_buffer();
    if (!ml_features) return false;
    
    if (!process_image(fb)) {
        return false;
    }
    
    ei_impulse_result_t result = { 0 };
    signal_t signal;
    signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
    signal.get_data = &raw_feature_get_data;
    
    // run_classifier
    EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
    if (res != EI_IMPULSE_OK) {
        Serial.printf("ML Error: %d\n", res);
        return false;
    }
    
    // Clear old detections
    num_latest_detections = 0;
    
    // Extract detections
#if EI_CLASSIFIER_OBJECT_DETECTION == 1
    for (size_t i = 0; i < result.bounding_boxes_count; i++) {
        ei_impulse_result_bounding_box_t bb = result.bounding_boxes[i];
        
        // Check confidence
        if (bb.value >= 0.3) {
            if (num_latest_detections < MAX_ML_DETECTIONS) {
                ml_detection_t *det = &latest_detections[num_latest_detections++];
                det->x = bb.x;
                det->y = bb.y;
                det->width = bb.width;
                det->height = bb.height;
                det->value = bb.value;
                
                // Safely copy label string
                strncpy(det->label, bb.label, sizeof(det->label) - 1);
                det->label[sizeof(det->label) - 1] = '\0';
                
                // Log for debugging
                Serial.printf("ML Detected: %s (%.0f%%) at x:%d y:%d\n", bb.label, bb.value * 100, bb.x, bb.y);
            }
        }
    }
#endif

    return true;
}
