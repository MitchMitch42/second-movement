/*
 * MIT License
 *
 * Copyright (c) 2026 Mitch
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <stdlib.h>
#include <string.h>
#include "adc.h"
#include "blink_receiver_face.h"
#include "delay.h"
#include "watch.h"
#include "filesystem.h"
#include "watch_utility.h"
#include "zones.h"

//#ifdef HAS_IR_SENSOR

// Descending two-tone fail sound
static int8_t fail_sound[] = {
    BUZZER_NOTE_E5, 6,
    BUZZER_NOTE_REST, 2,
    BUZZER_NOTE_C4, 12,
    0
};

// Ascending three-tone triumph sound
static int8_t triumph_sound[] = {
    BUZZER_NOTE_C5, 4,
    BUZZER_NOTE_REST, 1,
    BUZZER_NOTE_E5, 4,
    BUZZER_NOTE_REST, 1,
    BUZZER_NOTE_G6, 8,
    0
};

#define BR_DEBUG 0

size_t blink_receiver_debug_idx = 0;

// Each data bit is sampled eight times. Start bits are bright.
// The first packet requests a following packet.
// Packets: 0xA3D8C0A9, 0x132370D9.
bool debug_sample_array[] = {
1, 1, 1, 1, 1, 1, 1, 1, // bright start bit

// 0xA3D8C0A9
1, 1, 1, 1, 1, 1, 1, 1, // 1 (A)
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1
0, 0, 0, 0, 0, 0, 0, 0, // 0

0, 0, 0, 0, 0, 0, 0, 0, // 0 (3)
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1
1, 1, 1, 1, 1, 1, 1, 1, // 1

1, 1, 1, 1, 1, 1, 1, 1, // 1 (D)
1, 1, 1, 1, 1, 1, 1, 1, // 1
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1

1, 1, 1, 1, 1, 1, 1, 1, // 1 (8)
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0

1, 1, 1, 1, 1, 1, 1, 1, // 1 (C)
1, 1, 1, 1, 1, 1, 1, 1, // 1
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0

0, 0, 0, 0, 0, 0, 0, 0, // 0 (0)
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0

1, 1, 1, 1, 1, 1, 1, 1, // 1 (A)
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1
0, 0, 0, 0, 0, 0, 0, 0, // 0

1, 1, 1, 1, 1, 1, 1, 1, // 1 (9)
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1,  // 1

0, 0, 0, 0, 0, 0, 0, 0, // stop bit
1, 1, 1, 1, 1, 1, 1, 1, // bright start bit

// 0x132370D9
0, 0, 0, 0, 0, 0, 0, 0, // 0 (1)
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1

0, 0, 0, 0, 0, 0, 0, 0, // 0 (3)
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1
1, 1, 1, 1, 1, 1, 1, 1, // 1

0, 0, 0, 0, 0, 0, 0, 0, // 0 (2)
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1
0, 0, 0, 0, 0, 0, 0, 0, // 0

0, 0, 0, 0, 0, 0, 0, 0, // 0 (3)
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1
1, 1, 1, 1, 1, 1, 1, 1, // 1

0, 0, 0, 0, 0, 0, 0, 0, // 0 (7)
1, 1, 1, 1, 1, 1, 1, 1, // 1
1, 1, 1, 1, 1, 1, 1, 1, // 1
1, 1, 1, 1, 1, 1, 1, 1, // 1

0, 0, 0, 0, 0, 0, 0, 0, // 0 (0)
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0

1, 1, 1, 1, 1, 1, 1, 1, // 1 (D)
1, 1, 1, 1, 1, 1, 1, 1, // 1
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1, // 1

1, 1, 1, 1, 1, 1, 1, 1, // 1 (9)
0, 0, 0, 0, 0, 0, 0, 0, // 0
0, 0, 0, 0, 0, 0, 0, 0, // 0
1, 1, 1, 1, 1, 1, 1, 1  // 1
};

// ---------------------------
// Transmission 
// ---------------------------

/**
 * @brief Reads the light sensor.
 */
uint16_t blink_receiver_read_sensor(void) {
    HAL_GPIO_IR_ENABLE_out();
    HAL_GPIO_IR_ENABLE_clr();
    HAL_GPIO_IRSENSE_pmuxen(HAL_GPIO_PMUX_ADC);
    adc_init();
    adc_enable();
    uint16_t ret= adc_get_analog_value(HAL_GPIO_IRSENSE_pin());
    if (BR_DEBUG) {
        ret = debug_sample_array[blink_receiver_debug_idx++ % (sizeof(debug_sample_array) / sizeof(debug_sample_array[0]))]
            ? 0 : UINT16_MAX;
    }
    adc_disable();
    HAL_GPIO_IRSENSE_pmuxdis();
    HAL_GPIO_IRSENSE_off();
    HAL_GPIO_IR_ENABLE_off();
    return ret;
}

/**
 * @brief Calculates CRC-8/SMBUS over the three packet bytes(bits 31..8 of packet, MSB first)
 *        Polynomial 0x07, initial value 0, no reflection or final XOR.
 *        Example: A3 D8 C0 -> A9.
 */
uint8_t blink_receiver_calculate_checksum(uint8_t data_1, uint8_t data_2, uint8_t data_3)
{
    uint8_t bytes[] = {data_1, data_2, data_3};
    uint8_t crc = 0;
    for (uint8_t i = 0; i < 3; i++) {
        crc ^= bytes[i];
        for (uint8_t bit = 0; bit < 8; bit++)
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80) ? 0x07 : 0));
    }
    return crc;
}


// ---------------------------
// Command execution 
// ---------------------------

/**
 * @brief Sets the clock from a received time. Can synchronize to the timestamp when packet was received.  
 */
void blink_receiver_handle_command_time(uint32_t packet, uint16_t subsecond, uint8_t frequency, bool log)
{
    blink_receiver_packet_data_t data = { .reg = packet };
    
    if (data.time.sync) {
        //Synchronizes the clock. The transmitting program makes sure last bit of the packet 
        //arrives exactly when a "new" second starts, so the timestamp of the packet is known by the millisecond (hich is 0).
        //We stop the watch for a few ms (up to 999ms), until the watch is synchronized to the packet.
        uint16_t ms= (uint16_t)((((double)subsecond * 1000.0) / (double)frequency) + 0.5); 
        watch_rtc_enable(false);
        delay_ms(ms); // delay clock
        watch_rtc_enable(true);
    }

    watch_date_time_t date_time = movement_get_local_date_time();
    date_time.unit.second = data.time.second;
    date_time.unit.minute = data.time.minute;
    date_time.unit.hour = data.time.hour;
    movement_set_local_date_time(date_time);

    if (log) {
        watch_display_text(WATCH_POSITION_TOP_LEFT, "T ");
        watch_display_text(WATCH_POSITION_TOP_RIGHT, "  ");
        watch_display_text(WATCH_POSITION_BOTTOM, "      ");
        char outputString[4];
        snprintf(outputString, 3, "%02d", date_time.unit.hour);
        watch_display_string(outputString, 4);
        snprintf(outputString, 3, "%02d", date_time.unit.minute);
        watch_display_string(outputString, 6);
        snprintf(outputString, 3, "%02d", date_time.unit.second);
        watch_display_string(outputString, 8);
        if(data.time.sync) {
            snprintf(outputString, 4, "%3d", subsecond);
            watch_display_string(outputString, 1);
        }
        watch_set_colon();
    }
}

/**
 * @brief Sets the date from a received date.
 */
void blink_receiver_handle_command_date(uint32_t packet, bool log)
{
    blink_receiver_packet_data_t data = { .reg = packet };

    watch_date_time_t date_time = movement_get_local_date_time();
    date_time.unit.day = data.date.day;
    date_time.unit.month = data.date.month;
    date_time.unit.year = data.date.year; 
    movement_set_local_date_time(date_time);

    if (log) {
        watch_display_text(WATCH_POSITION_TOP_LEFT, "DA");
        watch_display_text(WATCH_POSITION_TOP_RIGHT, "  ");
        watch_display_text(WATCH_POSITION_BOTTOM, "      ");
        char outputString[5];
        snprintf(outputString, 3, "%2d", data.date.day);
        watch_display_string(outputString, 2);
        snprintf(outputString, 3, "%02d", data.date.month);
        watch_display_string(outputString, 8);
        snprintf(outputString, 5, "%04d", (data.date.year) + 2020);
        watch_display_string(outputString, 4);
    }
}

/**
 * @brief Sets the received time zone.
 */
static bool blink_receiver_handle_command_zone(uint32_t packet, bool log) {
    blink_receiver_packet_data_t zone_packet = { .reg = packet };
    if (zone_packet.zone.index >= NUM_ZONE_NAMES) {
        return false;
    }
    movement_set_timezone_index(zone_packet.zone.index);
    movement_store_settings();

    if (log) {
        watch_display_text(WATCH_POSITION_TOP_LEFT, "ZN");
        watch_display_text(WATCH_POSITION_TOP_RIGHT, "  ");
        watch_display_text(WATCH_POSITION_BOTTOM, "      ");
        watch_display_text(WATCH_POSITION_BOTTOM, (char *)watch_utility_time_zone_name_at_index(zone_packet.zone.index));
    }
    return true;
}

/**
 * @brief Stores a received coordinate (latiitude or longitude).
 */
static void blink_receiver_handle_command_location(uint32_t packet, bool is_latitude, bool log) {
    blink_receiver_packet_data_t location_packet = { .reg = packet };
    int16_t value = (int16_t)location_packet.location.value;

    movement_location_t maybe_location = {0};
    filesystem_read_file("location.u32", (char *) &maybe_location.reg, sizeof(movement_location_t));

    movement_location_t new_location;
    new_location.bit.latitude = is_latitude ? value : maybe_location.bit.latitude;
    new_location.bit.longitude = !is_latitude ? value : maybe_location.bit.longitude;

    if (new_location.reg != maybe_location.reg) {
        filesystem_write_file("location.u32", (char *) &new_location.reg, sizeof(movement_location_t));
    }

    if (log) {
        watch_display_text(WATCH_POSITION_TOP_LEFT, is_latitude ? "LA" : "LO");
        watch_display_text(WATCH_POSITION_TOP_RIGHT, "  ");
        watch_display_text(WATCH_POSITION_BOTTOM, "      ");
        char buf[7];
        snprintf(buf, sizeof(buf), is_latitude ? "%c %04d" : "%c%05d", value < 0 ? '-' : '+', abs(value));
        watch_display_text(WATCH_POSITION_BOTTOM, buf);
    }
}

/**
 * @brief Sets the LED color from a received RGB command.
 */
static void blink_receiver_handle_command_set_led(uint32_t packet) {
    blink_receiver_packet_data_t led_packet = { .reg = packet };
    movement_color_t color = {
        .red = led_packet.led.red,
        .green = led_packet.led.green,
        .blue = led_packet.led.blue
    };
    movement_set_backlight_color(color);
    movement_force_led_on(color.red | color.red << 4,
                          color.green | color.green << 4,
                          color.blue | color.blue << 4);
}

/**
 * @brief Executes a received command.
 */
bool blink_receiver_execute_packet(uint32_t packet, uint16_t subsecond, uint8_t frequency, bool log) {
    blink_receiver_packet_data_t data = { .reg = packet };
    switch(data.header.type) {
        case BLINK_RECEIVER_HEADER_TIMESET:     
            blink_receiver_handle_command_time(packet, subsecond, frequency, log);
            break;
        case BLINK_RECEIVER_HEADER_DATESET:
            blink_receiver_handle_command_date(packet, log);
            break;
        case BLINK_RECEIVER_HEADER_LATITUDE:
            blink_receiver_handle_command_location(packet, true, log);
            break;
        case BLINK_RECEIVER_HEADER_LONGITUDE:
            blink_receiver_handle_command_location(packet, false, log);
            break;
        case BLINK_RECEIVER_HEADER_SET_ZONE:
            if (!blink_receiver_handle_command_zone(packet, log)) {
                watch_display_text(WATCH_POSITION_TOP_LEFT, "MZ"); // unknown zone
                return false;
            }
            break;
        case BLINK_RECEIVER_HEADER_SET_LED:
            blink_receiver_handle_command_set_led(packet);
            break;
        case BLINK_RECEIVER_HEADER_TEST:
            watch_display_text(WATCH_POSITION_TOP_LEFT, "XX"); // test header
            break;
        default: 
            watch_display_text(WATCH_POSITION_TOP_LEFT, "MH"); // unknown header
            return false;
    }
    return true;
}

/**
 * @brief Attempts to recover a packet with ambiguous bits by flipping subsets of the ambiguous bits.
 * @param packet The original packet.
 * @param ambiguous_bits A bitmask indicating which bits are ambiguous.
 * @param ambiguous_bits_count Number of ambiguous bits in the mask.
 * @return The recovered packet if a single valid one is found, otherwise the original packet.
 */
static uint32_t blink_receiver_recover_packet(uint32_t packet, uint32_t ambiguous_bits, uint8_t ambiguous_bits_count) {
    if (ambiguous_bits_count == 0) {
        return packet; 
    }

    bool found = false;
    uint32_t result = 0;
    // (flips-1)&ambiguous produces the next smaller combination of ambiguous bits
    for (uint32_t flips = ambiguous_bits; flips != 0; flips = (flips - 1) & ambiguous_bits) {
        blink_receiver_packet_data_t candidate = { .reg = packet ^ flips }; //flip a subset of ambiguous bits
        if (blink_receiver_calculate_checksum(candidate.bytes.byte_1, candidate.bytes.byte_2,
                                              candidate.bytes.byte_3) == candidate.bytes.checksum) {
            if (found) return packet; //only one valid recovery allowed
            found = true;
            result = candidate.reg;
        }
    }
    return found ? result : packet;
}

/**
 * @brief Validates and processes a received packet.
 */
bool blink_receiver_process_packet(blink_receiver_state_t *state, uint32_t packet, uint16_t subsecond) {    
    char outputString[9];
    bool pass = true;
    blink_receiver_packet_data_t data = { .reg = packet };

    uint8_t checksum = blink_receiver_calculate_checksum(data.bytes.byte_1, data.bytes.byte_2, data.bytes.byte_3);
    bool valid = checksum == data.bytes.checksum;
    if (!valid) {
        //invalid checksum, attempt recovery
        uint32_t recovered = blink_receiver_recover_packet(packet, state->ambiguous_bits, state->ambiguous_bits_count);
        if (recovered != packet) {
            //recovery successful
            packet = recovered;
            state->packets[state->current_package] = packet;
            data.reg = packet;
            valid = true;
        }
    }
    snprintf(outputString, 9, "%08x", packet);
    watch_display_string(outputString, 2);
    if (valid) {
        //correct checksum
        if (data.header.multipacket) {
            //multipacket
            if (state->current_package + 1 < MAX_PACKAGE_COUNT) {
                watch_display_text(WATCH_POSITION_TOP_LEFT, "MU"); //one of multiple packages received
                return true;
            } else {
                watch_display_text(WATCH_POSITION_TOP_LEFT, "MM"); // too many packages
                pass = false;
            }
        } else { 
            //multipacket bit not set: process received packet(s)
            for (uint8_t i = 0; i <= state->current_package && pass; i++) {
                pass= blink_receiver_execute_packet(state->packets[i], subsecond, state->read_frequency, i == state->current_package);
            }
        }
    } else {
        //wrong checksum
        pass = false;
        snprintf(outputString, 3, "%02x", checksum);
        watch_display_text(WATCH_POSITION_TOP_LEFT, outputString);
    }
    
    if (pass) {
        movement_play_sequence(triumph_sound, BUZZER_PRIORITY_ALARM);
    } else {
        movement_play_sequence(fail_sound, BUZZER_PRIORITY_ALARM);
    }

    return false;
}

/**
 * @brief Counts the bright samples in a bit.
 */
uint8_t blink_receiver_count_bright_samples(uint8_t samples_per_bit, bool *samples) {
    uint8_t bright_sample_count = 0;
    for (int i = 0; i < samples_per_bit; i++) {
        if (samples[i]) bright_sample_count++;
    }
    return bright_sample_count;
}

/**
 * @brief Packs samples into a bit pattern.
 */
static uint16_t blink_receiver_pack_samples(uint8_t samples_per_bit, bool *samples) {
    uint16_t pattern = 0;
    for (uint8_t i = 0; i < samples_per_bit; i++) {
        pattern = (uint16_t)((pattern << 1) | (samples[i] ? 1u : 0u));
    }
    return pattern;
}

/**
 * @brief Read one sample
 * @param waiting_for_start true if currently searching for start bit. false if start bit was received and actual packet is transmitted.
 */
static blink_receiver_mode blink_receiver_read_sample(bool waiting_for_start, blink_receiver_state_t *state, uint16_t subsecond) {
    blink_receiver_mode next_mode = waiting_for_start ? BLINK_RECEIVER_MODE_WAIT_FOR_START_BIT : BLINK_RECEIVER_MODE_RECORD;

    // here the actual readout of the sensor happens
    bool bright = blink_receiver_read_sensor() < state->light_level_border;

    if (!waiting_for_start || state->samples_received > 0 || bright) {
        //collect one sample
        state->samples[state->samples_received] = bright;
        state->samples_received++;

        if (state->samples_received == state->samples_per_bit) {
            //enough samples received for a single bit
            state->samples_received = 0;
            uint8_t bright_count = blink_receiver_count_bright_samples(state->samples_per_bit, state->samples);
            bool bit_is_bright;
            if (state->samples_per_bit % 2 == 0 && bright_count == state->samples_per_bit / 2) {
                // if equal: favor last sample, as transmission is more likely too slow than too fast.
                bit_is_bright = state->samples[state->samples_per_bit - 1];
            } else {
                bit_is_bright = bright_count > state->samples_per_bit / 2;
            }

            if (waiting_for_start) {
                //waiting for start bit
                if (bit_is_bright) {
                    //enough bright samples detected: transmission of package has started
                    state->bits_received = 0;
                    state->packets[state->current_package] = 0;
                    state->ambiguous_bits = 0;
                    state->ambiguous_bits_count = 0;
                    for (int i = 0; i <= BITS_PER_PACKAGE; i++) {
                        state->sample_history[i] = 0;
                    }
                    state->sample_history[0] =
                        blink_receiver_pack_samples(state->samples_per_bit, state->samples);
                    next_mode = BLINK_RECEIVER_MODE_RECORD;
                }
            } else {
                //start signal received: record the next packet (32 bit, 32*samples_per_bit samples)
                state->sample_history[state->bits_received + 1] = blink_receiver_pack_samples(state->samples_per_bit, state->samples);
                state->packets[state->current_package] = state->packets[state->current_package] << 1;
                if (bit_is_bright) {
                    state->packets[state->current_package] += 1;
                }
                state->bits_received++;

                //mark ambiguous bits if the margin is small
                int margin = 2 * bright_count - state->samples_per_bit; // counts the difference between bright and dark samples
                if (state->samples_per_bit > 1 && margin >= -1 && margin <= 1 && state->ambiguous_bits_count < state->recover_bits) {
                    state->ambiguous_bits |= 1u << (BITS_PER_PACKAGE - state->bits_received);
                    state->ambiguous_bits_count++;
                }

                if (state->bits_received == BITS_PER_PACKAGE) {
                    // 32bit package complete
                    if (blink_receiver_process_packet(state, state->packets[state->current_package], subsecond)) {
                        //another package is coming
                        state->bits_received = 0;
                        state->current_package++;
                        next_mode = BLINK_RECEIVER_MODE_WAIT_FOR_START_BIT;
                    } else {
                        //transmission complete
                        movement_request_tick_frequency(state->idle_frequency);
                        next_mode = BLINK_RECEIVER_MODE_IDLE;
                    }
                }
            }
            
        }
    }
    return next_mode;
}

// ---------------------------
// Settings 
// ---------------------------

/**
 * @brief Displays the selected setting.
 */
static void blink_receiver_display_settings(blink_receiver_state_t *state) {
    char buf[6];
    watch_display_text(WATCH_POSITION_TOP_RIGHT, "  ");
    watch_display_text(WATCH_POSITION_BOTTOM, "      ");

    switch (state->settings_state) {
        case 0:
            watch_display_text(WATCH_POSITION_TOP_LEFT, "FC");
            snprintf(buf, sizeof(buf), "%2u", state->read_frequency);
            watch_display_string(buf, 2);
            break;
        case 1:
            watch_display_text(WATCH_POSITION_TOP_LEFT, "SA");
            snprintf(buf, sizeof(buf), "%2u", state->samples_per_bit);
            watch_display_string(buf, 2);
            break;
        case 2:
            watch_display_text(WATCH_POSITION_TOP_LEFT, "DF");
            snprintf(buf, sizeof(buf), "%2u", state->idle_frequency);
            watch_display_string(buf, 2);
            break;
        case 3:
            watch_display_text(WATCH_POSITION_TOP_LEFT, "LL");
            snprintf(buf, sizeof(buf), "%5u", state->light_level_border);
            watch_display_string(buf, 4);
            break;
        case 4:
            watch_display_text(WATCH_POSITION_TOP_LEFT, "CO");
            snprintf(buf, sizeof(buf), "%2u", state->recover_bits);
            watch_display_string(buf, 2);
            break;
        default:
            break;
    }
}

/**
 * @brief Advances the selected setting.
 */
static void blink_receiver_advance_setting(blink_receiver_state_t *state) {
    switch (state->settings_state) {
        case 0:
            state->read_frequency = state->read_frequency * 2 > MAX_FREQUENCY ? 1 : state->read_frequency * 2;
            break;
        case 1:
            state->samples_per_bit = state->samples_per_bit < 16 ? state->samples_per_bit + 1 : state->samples_per_bit * 2;
            if (state->samples_per_bit > MAX_SAMPLES_PER_BIT) state->samples_per_bit = 1;
            break;
        case 2:
            state->idle_frequency = state->idle_frequency * 2 > MAX_FREQUENCY ? 1 : state->idle_frequency * 2;
            break;
        case 3:
            state->light_level_border += 50;
            if (state->light_level_border > MAX_LIGHT_LEVEL_BORDER) state->light_level_border = MIN_LIGHT_LEVEL_BORDER;
            break;
        case 4:
            state->recover_bits = state->recover_bits < MAX_RECOVER_BITS ? state->recover_bits + 1 : 0;
            break;
        default:
            break;
    }
}

// ---------------------------
// History 
// ---------------------------

/**
 * @brief Displays the selected sample history.
 */
static void blink_receiver_display_history(blink_receiver_state_t *state) {
    char buf[11] = "          ";
    uint8_t bit_index = state->samples_per_bit > 8
        ? state->history_position / 2 : state->history_position;
    uint8_t sample_start = state->samples_per_bit > 8 && state->history_position % 2 ? 8 : 0;
    uint8_t visible_samples = state->samples_per_bit > sample_start
        ? state->samples_per_bit - sample_start : 0;
    if (visible_samples > 8) visible_samples = 8;

    snprintf(buf + 2, 3, "%2u", (unsigned)bit_index);
    for (uint8_t i = 0; i < visible_samples; i++) {
        uint8_t sample_index = sample_start + i;
        uint8_t shift = state->samples_per_bit - sample_index - 1;
        buf[i < 2 ? i : i + 2] = state->sample_history[bit_index] & (1u << shift) ? '1' : '0';
    }

    watch_display_string(buf, 0);
}

/**
 * @brief Moves through the sample history.
 */
static void blink_receiver_move_history(blink_receiver_state_t *state, int8_t direction) {
    uint8_t history_length = (BITS_PER_PACKAGE + 1) * (state->samples_per_bit > 8 ? 2 : 1);
    state->history_position = (state->history_position + history_length + direction) % history_length;
    blink_receiver_display_history(state);
}

// ---------------------------
// Basic functions 
// ---------------------------

/**
 * @brief Returns to the light display.
 */
static void blink_receiver_go_to_reading_state(blink_receiver_state_t *state) {
    state->mode = BLINK_RECEIVER_MODE_DISPLAY_CURRENT_LIGHT;
    movement_request_tick_frequency(state->idle_frequency);
    movement_force_led_off();
    watch_clear_display();
    watch_display_text_with_fallback(WATCH_POSITION_TOP_LEFT, "BLI", "BL");
}

void blink_receiver_face_setup(uint8_t watch_face_index, void ** context_ptr) {
    (void) watch_face_index;
    if (*context_ptr == NULL) {
        *context_ptr = malloc(sizeof(blink_receiver_state_t));
        memset(*context_ptr, 0, sizeof(blink_receiver_state_t));
        blink_receiver_state_t *state = (blink_receiver_state_t *) *context_ptr;

        state->samples = malloc(MAX_SAMPLES_PER_BIT * sizeof(*state->samples));
        state->sample_history = malloc((BITS_PER_PACKAGE + 1) * sizeof(*state->sample_history));
        state->packets = malloc(MAX_PACKAGE_COUNT * sizeof(uint32_t));
        state->light_level_border = DEFAULT_LIGHT_LEVEL_BORDER; 
        state->samples_per_bit = DEFAULT_SAMPLES_PER_BIT;
        state->read_frequency = DEFAULT_READ_FREQUENCY;
        state->idle_frequency = DEFAULT_IDLE_FREQUENCY;
        state->recover_bits = DEFAULT_RECOVER_BITS;
    }
}

void blink_receiver_face_activate(void *context) {
    (void) context;
    blink_receiver_state_t *state = (blink_receiver_state_t *)context;
}

bool blink_receiver_face_loop(movement_event_t event, void *context) {
    blink_receiver_state_t *state = (blink_receiver_state_t *)context;
    char buf[7];
    switch (event.event_type) {
        case EVENT_NONE:
            break;
        case EVENT_ACTIVATE:
            blink_receiver_go_to_reading_state(state);
            break;
        case EVENT_TICK:
            switch (state->mode) {
                case BLINK_RECEIVER_MODE_DISPLAY_CURRENT_LIGHT:
                    // starting state: show current light value          
                    snprintf(buf, 7, "%-6d", blink_receiver_read_sensor());
                    watch_display_text(WATCH_POSITION_BOTTOM, buf);
                    break;            
                case BLINK_RECEIVER_MODE_WAIT_FOR_START_BIT:     
                    // listening for start bit
                    state->mode = blink_receiver_read_sample(true, state, event.subsecond);
                    if(state->mode == BLINK_RECEIVER_MODE_RECORD) {
                        watch_display_string("  SAMPLE", 2);
                    }
                    break;   
                case BLINK_RECEIVER_MODE_RECORD: 
                    // recording a package    
                    state->mode = blink_receiver_read_sample(false, state, event.subsecond);
                    break;
                default: //IDLE and SETTINGS and HISTORY
                    break;
            }
            break;
        case EVENT_ALARM_BUTTON_UP:
            // Start or interrupt listening to incoming transmission
            switch (state->mode) {
                case BLINK_RECEIVER_MODE_DISPLAY_CURRENT_LIGHT:
                case BLINK_RECEIVER_MODE_IDLE:
                    // start listening
                    watch_buzzer_play_note(BUZZER_NOTE_E5, 100);
                    state->samples_received = 0;
                    state->current_package = 0;
                    state->mode = BLINK_RECEIVER_MODE_WAIT_FOR_START_BIT;
                    watch_display_string("  START ", 2);
                    blink_receiver_debug_idx = 0;
                    movement_request_tick_frequency(state->read_frequency);
                    movement_force_led_off();
                    break;
                case BLINK_RECEIVER_MODE_WAIT_FOR_START_BIT:
                case BLINK_RECEIVER_MODE_RECORD:
                    // interrupt listening
                    //watch_buzzer_play_note(BUZZER_NOTE_E4, 200);
                    blink_receiver_go_to_reading_state(state);
                    break;
                case BLINK_RECEIVER_MODE_HISTORY:
                    // move to next history position
                    blink_receiver_move_history(state, 1);
                    break;
                case BLINK_RECEIVER_MODE_SETTING:
                    // advance setting
                    blink_receiver_advance_setting(state);
                    blink_receiver_display_settings(state);
                    break;
                default:
                    break;
            }
            break;
        case EVENT_ALARM_LONG_PRESS:
            switch (state->mode) {
                case BLINK_RECEIVER_MODE_HISTORY:
                    // exit history
                    blink_receiver_go_to_reading_state(state);
                    break;
                case BLINK_RECEIVER_MODE_DISPLAY_CURRENT_LIGHT:
                case BLINK_RECEIVER_MODE_IDLE:
                    // enter history
                    state->history_position = 0;
                    state->mode = BLINK_RECEIVER_MODE_HISTORY;
                    blink_receiver_display_history(state);
                    break;
                default:
                    break;
            }
            break;
        case EVENT_LIGHT_BUTTON_UP:
            switch (state->mode) {
                case BLINK_RECEIVER_MODE_HISTORY:
                    // move to previous history position
                    blink_receiver_move_history(state, -1);
                    break;
                case BLINK_RECEIVER_MODE_SETTING:
                    // go to next setting
                    state->settings_state++;
                    if (state->settings_state > 4) {
                        blink_receiver_go_to_reading_state(state); // exit settings
                    } else {
                        blink_receiver_display_settings(state);
                    }
                    break;
                case BLINK_RECEIVER_MODE_DISPLAY_CURRENT_LIGHT:
                case BLINK_RECEIVER_MODE_IDLE:
                    // enter settings
                    state->settings_state = 0;
                    state->mode = BLINK_RECEIVER_MODE_SETTING;
                    blink_receiver_display_settings(state);
                    break;
                default:
                    break;
            }
            break;
        case EVENT_LIGHT_LONG_PRESS:
            // exit settings
            switch (state->mode) {
                case BLINK_RECEIVER_MODE_SETTING:
                    blink_receiver_go_to_reading_state(state); // exit settings
                    break;
                case BLINK_RECEIVER_MODE_DISPLAY_CURRENT_LIGHT:
                    // idle (to freeze current light value)
                    state->mode = BLINK_RECEIVER_MODE_IDLE;
                    break;
                default:
                    break;
            }
            break;
        case EVENT_LIGHT_BUTTON_DOWN:
            break; //led suppressed
        case EVENT_TIMEOUT:
            //movement_move_to_face(0);
            break;
        default:
            return movement_default_loop_handler(event);
    }

    return false;
}

void blink_receiver_face_resign(void *context) {
    (void) context;
    movement_request_tick_frequency(1);
}

//#endif // HAS_IR_SENSOR
