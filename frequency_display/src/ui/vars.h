#ifndef EEZ_LVGL_UI_VARS_H
#define EEZ_LVGL_UI_VARS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// enum declarations

// Flow global variables

enum FlowGlobalVariables {
    FLOW_GLOBAL_VARIABLE_FREQUENCY = 0,
    FLOW_GLOBAL_VARIABLE_CPU_USAGE = 1,
    FLOW_GLOBAL_VARIABLE_MEMORY_USAGE = 2
};

// Native global variables

extern const char *get_var_frequency();
extern void set_var_frequency(const char *value);
extern const char *get_var_cpu_usage();
extern void set_var_cpu_usage(const char *value);
extern const char *get_var_memory_usage();
extern void set_var_memory_usage(const char *value);

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_VARS_H*/