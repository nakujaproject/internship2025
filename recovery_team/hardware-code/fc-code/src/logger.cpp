/**
 * @file logger.cpp
 * @brief Implement onboard logger class functions
 *
*/

#include "logger.h"
#include "data_types.h"
#include "defs.h"

telemetry_type_t t;
char pckt_buff[150];


/**
 * @brief class constructor 
 * pass the chip select pin as a parameter for that class instance
 * 
 * @param cs_pin chip select pin
 * @param flash_led LED to show formatting status
 * @param filename the filename of the file being created
 * @param file_size the size of the file being created
*/
DataLogger::DataLogger(uint8_t cs_pin, uint8_t led_pin, char* filename, SerialFlashFile file, uint32_t filesize) {
    this->_cs_pin = cs_pin;
    this->_led_pin = led_pin;
    this->_file_size = filesize;

    strcpy(this->_filename, filename);
    this->_file = file;

}

/**
 * @brief format the flash memory
 * @param none
*/
void DataLogger::loggerFormat() {
    this->loggerEquals();
    Serial.println(F("Formatting flash memory..."));
 
    SerialFlash.eraseAll();

    if(SerialFlash.create("dummy.txt", 100)) {
        Serial.println(F("Created dummy file "));
        SerialFlashFile file;
        file = SerialFlash.open("dummy.txt");
        file.write("Recovery team", 14);
        file.close();
    } else {
        Serial.println(F("Failed to create dummy file "));
    }   
    
    Serial.println(F("Done"));



    this->loggerEquals();
}

/**
 * @brief Initialize the flash memory 
 * @return true on success and false on fail
 * 
*/
bool DataLogger::loggerInit() {
    char filename[20];

    if (!SerialFlash.begin(this->_cs_pin)) {
        return false;

    } else {





            if(SerialFlash.exists(this->_filename)) {
                Serial.println("flight_data.txt file found. Erasing file contents");
                SerialFlashFile flight_file;
                flight_file = SerialFlash.open(this->_filename);
                flight_file.erase();
                Serial.println("Done erasing file contents");
            } else {
                Serial.println("flightk_data.txt file does not exist. Creating file...");
                uint8_t file_create_status = SerialFlash.createErasable(this->_filename, this->_file_size);
                if (!file_create_status) {
                    Serial.println(F("Failed to create file"));
                } else {
                    Serial.println(F("Created flight_data.txt file. Ready for data logging!"));
                    this->_file = SerialFlash.open(this->_filename);
                }

            }

        

        return true;
    }
}

/**
 * @brief test the flash memory write and read function by reading and 
 * writing a variable to it
 * @param none
 * @return true if R/W OK, false otherwise
 * 
*/
void DataLogger::loggerTest() {
    char tst_var[15] = "FlashTesting";
}

/**
 * @brief write the provided data to the file created
 * @param data this is a struct pointer to the struct that contains the data that needs to 
 * be written to the memory
 * 
 * 
*/
    



    



void DataLogger::loggerWrite(telemetry_type_t packet) {
    extern gps_type_t gps_packet;
    extern altimeter_type_t altimeter_packet;
    telemetry_type_t telemetry_received_packet;
    

        
    
    sprintf(pckt_buff,
                "%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.8f,%.8f,%.2f,%u,%.2f,%.2f,%.2f,%.2f,%d,%d,%.2f,%d,%.2f,%.2f\n",
                packet.record_number,    // 0
                packet.operation_mode,   // 1  
                packet.state,            // 2
                packet.acc_data.ax,      // 3
                packet.acc_data.ay,      // 4
                packet.acc_data.az,      // 5
                packet.acc_data.pitch,   // 6
                packet.acc_data.roll,    // 7
                packet.gyro_data.gx,     // 8
                packet.gyro_data.gy,     // 9
                packet.gyro_data.gz,     // 10
                gps_packet.latitude,                        // 11
                gps_packet.longitude,                       // 12
                gps_packet.gps_altitude,                    // 13
                gps_packet.time,                            // 14 - GPS time
                altimeter_packet.pressure,                  // 15
                altimeter_packet.temperature,               // 16
                altimeter_packet.rel_altitude,              // 17
                altimeter_packet.velocity,                  // 18 - velocity
                packet.drogue_pin_state, // 19
                packet.main_chute_pin_state, // 20
                packet.battery_voltage,  // 21 - battery voltage
                packet.wifi_rssi,        // 22 - RSSI from telemetry packet
                altimeter_packet.kalman_altitude,           // 23 - 2D Kalman filtered altitude
                altimeter_packet.kalman_vertical_velocity   // 24 - 2D Kalman filtered vertical velocity
            ); 

    this->_file.write((uint8_t*)pckt_buff, strlen(pckt_buff));

    Serial.print("[LOGGED]: ");
    Serial.print(pckt_buff);
}


/**
 * @brief Read data from the start of the file to the end of the file 
 * 
 * @param _file_pointer pointer to where we want to start reading the file. By default, this value os 0
 * @param buffer char array to read the data into
*/
void DataLogger::loggerRead(uint8_t file_pointer, char buffer) {


}

/**
 * @brief print the data about the flash memory
 *  
*/
void DataLogger::loggerInfo() {
    uint8_t id[5];
    Serial.println(F("Data logging system check"));
    SerialFlash.readID(id);
    Serial.println(F("Data logging system OK!"));
    Serial.print(F("Capacity: "));
    Serial.print(SerialFlash.capacity( id ) / MB_SIZE_DIVISOR);
    Serial.println(" MB");

}

/**
 * @brief helper function to print spaces for data formatting
*/
void DataLogger::loggerSpaces() {
    for(int i = 0; i < 25; i++) {
        Serial.println(F(" "));
    }
}

/**
 * @brief helper function to print = for data formatting
*/
void DataLogger::loggerEquals() {
    Serial.println();
    for(int i = 0; i < 25; i++) {
        Serial.print("=");
    }
    Serial.println();
}
