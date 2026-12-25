// draw_video_menu, of render.c: open. 104 of 1036 instructions differ, and the code is the same as in the American release.
// One instruction is missing: in case 6, in front of the call of draw_slider, the original copies the address of current_equ_nr to a
// second register (`move fp,s0`) and uses the copy further down. The missing copy also swaps the registers s6 and s7 in the whole
// function, which makes the other differences. Tried: 25 forms of the two limits, of the call and of the tests behind it, and an
// empty loop at each of the 383 places between two statements. One in front of draw_slider("AMPLITUDE", ...) in case 7 leaves 87.

#include "common.h"

/*
================
draw_video_menu

The editor for the equations. formula_status says what the user is doing: 1 choosing an object, 2 one of its
variables, 3 a part of the equation, 4 its source variable, 5 an operand, 6 a number, 7 the two values of a wave
================
*/
void draw_video_menu(void)
{
    pulsecol = sinf(pulse) * 64.0f + 180.0f;
    pulse = pulse + 0.2;

    RectPacketShaded(0, 80 << 4, 640 << 4, 640 << 4, 64000, 2, 2, 2, 2, 2, 2, 64, 64);

    switch (formula_status) {
    case 1:
        draw_object_text();

        if (pad_read.PADLleft) {
            if (current_object > 0) {
                current_object--;
            }
        }
        if (pad_read.PADLright) {
            if (current_object + 1 < sizeof(object_name) / sizeof(object_name[0])) {
                current_object++;
            }
        }

        if (paddata.ONPADRleft) {    // empties it
            switch (object_name[current_object].type) {
            case 1:
                if (video_track[current_video_track].object_data[current_object]) {
                    memset(video_track[current_video_track].object_data[current_object], 0, sizeof(OBJECT_DATA));
                }
                break;
            case 2:
                if (video_track[current_video_track].light_data) {
                    memset(video_track[current_video_track].light_data, 0, sizeof(LIGHTS_DATA));
                }
                break;
            case 3:
                if (video_track[current_video_track].dve_data) {
                    memset(video_track[current_video_track].dve_data, 0, sizeof(DVE_DATA));
                }
                break;
            case 4:
                if (video_track[current_video_track].camera_data) {
                    memset(video_track[current_video_track].camera_data, 0, sizeof(CAMERA_DATA));
                }
                break;
            }
        }

        if (paddata.ONPADRdown) {
            formula_status = 2;

            switch (object_name[current_object].type) {
            case 1:
                if (!video_track[current_video_track].object_data[current_object]) {
                    RIFF *video_riff;

                    video_track[current_video_track].object_data[current_object] = render_new_object();

                    video_riff = add_to_video_palette(0, 1, "Test Video Object", 4);
                    if (!video_riff) {
                        return;
                    }
                    video_riff->data = video_track[current_video_track].object_data[current_object];
                    paste_video_riff(wave_track, current_object, current_video_track, video_riff);
                }
                break;
            case 2:
                if (!video_track[current_video_track].light_data) {
                    RIFF *video_riff;

                    video_track[current_video_track].light_data = render_new_lights();

                    video_riff = add_to_video_palette(0, 1, "Test Video Light", 5);
                    if (!video_riff) {
                        return;
                    }
                    video_riff->data = video_track[current_video_track].light_data;
                    paste_video_riff(particle_track, 0, current_video_track, video_riff);
                }
                break;
            case 3:
                if (!video_track[current_video_track].dve_data) {
                    RIFF *video_riff;

                    video_track[current_video_track].dve_data = render_new_dve();

                    video_riff = add_to_video_palette(0, 1, "Test Video DVE", 6);
                    if (!video_riff) {
                        return;
                    }
                    video_riff->data = video_track[current_video_track].dve_data;
                    paste_video_riff(deltamap_track, 0, current_video_track, video_riff);
                }
                break;
            case 4:
                if (!video_track[current_video_track].camera_data) {
                    RIFF *video_riff;

                    video_track[current_video_track].camera_data = render_new_camera();

                    video_riff = add_to_video_palette(0, 1, "Test Video Camera", 7);
                    if (!video_riff) {
                        return;
                    }
                    video_riff->data = video_track[current_video_track].camera_data;
                    paste_video_riff(palette_track, 0, current_video_track, video_riff);
                }
                break;
            }

            current_target_var = 0;
            current_source_var = 0;
            current_equ_nr = 0;
            current_equ_selection = 0;
            current_operand = 0;
            current_slider = 0;
        }
        break;
    case 2: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;

        draw_object_text();
        draw_target_text(object_name[current_object].type);

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);
        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        if (pad_read.PADLup) {
            if (current_target_var - 4 >= 0) {
                current_target_var -= 4;
            }
        }
        if (pad_read.PADLdown) {
            if (current_target_var + 4 < nr_vars) {
                current_target_var += 4;
            }
        }
        if (pad_read.PADLleft) {
            if (current_target_var > 0) {
                current_target_var--;
            }
        }
        if (pad_read.PADLright) {
            if (current_target_var + 1 < nr_vars) {
                current_target_var++;
            }
        }

        if (paddata.ONPADRdown) {
            GetEquation(current_video_track, current_object, current_target_var)->DestVarNr = current_target_var;
            formula_status = 3;
        }
        if (paddata.ONPADRup) {
            formula_status = 1;
        }
        break;
    }
    case 3: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);
        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        if (pad_read.PADLleft) {
            if (current_equ_selection >= 0) {
                current_equ_selection--;
            }
        }
        if (pad_read.PADLright) {
            if (current_equ_selection + 1 < 11) {
                current_equ_selection++;
            }
        }

        if (paddata.ONPADRdown) {
            if (current_equ_selection == -1) {
                formula_status = 2;
            } else if ((current_equ_selection & 1) == 0) {
                current_equ_nr = current_equ_selection / 2;
                formula_status = 4;
                current_source_var = equation->equ[current_equ_nr].SourceVarNr;
            } else {
                current_equ_nr = (current_equ_selection - 1) / 2;
                formula_status = 5;
                current_operand = equation->operand[current_equ_nr];
            }
        }
        if (paddata.ONPADRup) {
            formula_status = 2;
        }
        break;
    }
    case 4: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);
        draw_object_text();
        draw_source_text();

        if (equation) {
            draw_equation(target, equation, 0, 216);
        }
        if (paddata.ONPADRup) {
            formula_status = 2;
        }

        if (pad_read.PADLup) {
            if (current_source_var - 4 >= 0) {
                current_source_var -= 4;
            }
        }
        if (pad_read.PADLdown) {
            if (current_source_var + 4 < sizeof(source_var) / sizeof(source_var[0])) {
                current_source_var += 4;
            }
        }
        if (pad_read.PADLleft) {
            if (current_source_var > 0) {
                current_source_var--;
            }
        }
        if (pad_read.PADLright) {
            if (current_source_var + 1 < sizeof(source_var) / sizeof(source_var[0])) {
                current_source_var++;
            }
        }

        if (paddata.ONPADRdown) {
            equation->equ[current_equ_nr].SourceVarNr = current_source_var;
            formula_status = 3;

            if (source_var[current_source_var].type == 4) {
                formula_status = 6;
            }
            if (source_var[current_source_var].type == 1) {
                formula_status = 7;
            }
        }
        if (paddata.ONPADRup) {
            formula_status = 3;
        }
        break;
    }
    case 5: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);
        draw_operands();

        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        if (pad_read.PADLleft) {
            if (current_operand > 0) {
                current_operand--;
            }
        }
        if (pad_read.PADLright) {
            if (current_operand + 1 < sizeof(operand_types) / sizeof(operand_types[0])) {
                current_operand++;
            }
        }

        if (paddata.ONPADRdown) {
            equation->operand[current_equ_nr] = current_operand;
            formula_status = 3;
        }
        if (paddata.ONPADRup) {
            formula_status = 3;
        }
        break;
    }
    case 6: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;
        float step;
        float tmin;
        float tmax;

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);

        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        tmin = target->min;
        tmax = target->max;

        if (target->type == 1) {
            step = 1.0f;
        } else {
            step = (tmax - tmin) / 10000.0f;
        }

        draw_slider("VALUE", 200, 136, tmin, tmax, step, &equation->equ[current_equ_nr].value1, 1);

        equation->equ[current_equ_nr].value1 = tmin < equation->equ[current_equ_nr].value1
                ? equation->equ[current_equ_nr].value1 : tmin;
        equation->equ[current_equ_nr].value1 = equation->equ[current_equ_nr].value1 < tmax
                ? equation->equ[current_equ_nr].value1 : tmax;

        if (pad_read.PADLleft) {
            if (target->type == 1) {
                step = 1.0f;
            } else {
                step = (tmax - tmin) / 100000.0f * pad_read.PADLleft;
            }

            if (equation->equ[current_equ_nr].value1 > tmin) {
                equation->equ[current_equ_nr].value1 -= step;
                if (equation->equ[current_equ_nr].value1 < tmin) {
                    equation->equ[current_equ_nr].value1 = tmin;
                }
            }
        }
        if (pad_read.PADLright) {
            if (target->type == 1) {
                step = 1.0f;
            } else {
                step = (tmax - tmin) / 100000.0f * pad_read.PADLright;
            }

            if (equation->equ[current_equ_nr].value1 < tmax) {
                equation->equ[current_equ_nr].value1 += step;
            }
        }

        if (paddata.ONPADRdown) {
            formula_status = 3;
        }
        break;
    }
    case 7: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;
        int pulse_on;
        float step;
        float *edit_value;
        float source_min;
        float source_max;

        step = 0.0f;
        edit_value = NULL;

        source_min = 0.0f;
        source_max = 0.0f;
        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);

        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        if (current_slider == 0) {
            edit_value = &equation->equ[current_equ_nr].value1;

            source_min = source_var[current_source_var].min1;
            source_max = source_var[current_source_var].max1;

            step = (source_max - source_min) / 100000.0f;

            pulse_on = 1;
        } else {
            pulse_on = 0;
        }
        draw_slider("FREQUENCY", 180, 120, source_var[current_source_var].min1, source_var[current_source_var].max1,
                step, &equation->equ[current_equ_nr].value1, pulse_on);

        pulse_on = 0;
        if (current_slider == 1) {
            edit_value = &equation->equ[current_equ_nr].value2;
            source_min = target->min;
            source_max = target->max;

            step = (source_max - source_min) / 100000.0f;
            pulse_on = 1;
        }
        draw_slider("AMPLITUDE", 180, 144, source_var[current_source_var].min2, source_var[current_source_var].max2,
                step, &equation->equ[current_equ_nr].value2, pulse_on);

        if (*edit_value < source_min) {
            *edit_value = source_min;
        }
        if (*edit_value > source_max) {
            *edit_value = source_max;
        }

        if (pad_read.PADLleft) {
            if (*edit_value > source_min) {
                *edit_value -= step * pad_read.PADLleft;
                if (*edit_value < source_min) {
                    *edit_value = source_min;
                }
            }
        }
        if (pad_read.PADLright) {
            if (*edit_value < source_max) {
                *edit_value += step * pad_read.PADLright;
                if (*edit_value > source_max) {
                    *edit_value = source_max;
                }
            }
        }

        if (paddata.ONPADLup) {
            if (current_slider > 0) {
                current_slider--;
            }
        }
        if (paddata.ONPADLdown) {
            if (current_slider < 1) {
                current_slider++;
            }
        }
        if (paddata.ONPADRdown) {
            formula_status = 3;
        }
        break;
    }
    }
}
