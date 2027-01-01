#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <strings.h>
#include "passwords.h"

#define MSG_BUFLEN 64
#define WIFI_CONNECTED (WiFi.status() == WL_CONNECTED)

#define SUB_TOPIC_1 "car1_sub"
#define SUB_TOPIC_2 "car2_sub"
#define SUB_TOPIC_3 "car3_sub"

#define PUB_TOPIC_1 "car1_pub"
#define PUB_TOPIC_2 "car2_pub"
#define PUB_TOPIC_3 "car3_pub"

#define ERROR 1
#define SUCCESS 0

#define VBAT_GPIO 35
#define VBUS_GPIO 34

//topics för läsa distansvärde från angiven bil, strängar lagrad i arrays för enkelhet.
const char sub_topic[3][32] = {SUB_TOPIC_1,SUB_TOPIC_2,SUB_TOPIC_3};

//topics för publicera joystick-värde till angiven bil, strängar lagrad i arrays för enkelhet.
const char pub_topic[3][32] = {PUB_TOPIC_1,PUB_TOPIC_2,PUB_TOPIC_3};

uint32_t next_time_1s = 1000;
uint32_t next_time_250ms = 250;
uint32_t next_time_500ms = 0;
uint32_t next_time_60s = 0;
uint8_t uart_msg_cmpl = 0;
char uart_cmd[MSG_BUFLEN];
char msg[MSG_BUFLEN];


uint8_t wifi_shutdown_request = 0;
uint8_t wifi_connect_request = 0;
uint8_t wifi_currently_connecting = 0;
uint8_t wifi_disconnect_request = 0;
uint32_t wifi_connect_start_time = 0;
#define WIFI_CONNECT_TIMEOUT_MS 15000

uint8_t topic_selection = 0;

void every_1s(uint32_t current_time);
void led_blink(void);
void uart_recieve_char(void);
void wifi_connect(uint32_t current_time);
void mqtt_callback(char* topic, byte* payload, unsigned int length);
void connect_mqtt_every_1s(uint32_t current_time);
void handle_incoming_uart_cmds(uint32_t current_time);
void handle_wifi(uint32_t current_time);
void wifi_shutdown(void);
uint8_t adc_data_is_valid(void);
void wifi_disconnect(void);
void wifi_print_every_250ms(uint32_t current_time);
void handle_mqtt_topic(void);
void handle_mqtt_topic_changes(void);
uint8_t distance_data_is_valid(char *str);
void read_and_send_battery_status_over_uart_every_60s(uint32_t current_time);
void read_and_send_usb_status_over_uart_every_500ms(uint32_t current_time);
void read_and_send_current_time_over_uart(void);

WiFiClient espClient; //wifi-objekt.
PubSubClient client(espClient); //skapar mqtt-klienten.

void led_blink(void) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); //togglar.
}

void mqtt_callback(char* topic, uint8_t* uart_str, unsigned int length) { // Körs automatiskt när ett helt meddelande tagits emot på MQTT-topicen
    char str[4];

    if (length >= 4) { //längden får max vara 4 - 1 = 3.
        length = 3;
    }

    memcpy(str, uart_str, length); //gör om uint8_t till textsträng.
    str[length] = '\0'; //noll-terminator vid sista tecknet.

    //skriv aldrig utanför index.
    if(topic_selection >= 3 || topic_selection < 0){
        Serial.print("topic_invalid");
        Serial2.printf("topic_invalid%c", '\0');
        return;
    }

    if(!distance_data_is_valid(str))
    {
        Serial.print("dist_data_faulty_format");
        Serial2.printf("err:%s%c",str, '\0'); //error-meddelande över uart.
    }else{
        //kolla vilken topic (vilken bil) meddelandet kommer från och skicka strängen över uart.
        if(strcmp(topic, sub_topic[0]) == 0)
        {
            Serial2.printf("0,%s%c", str, '\0'); //skickar bil_0 distans till atmega (format: 1,255\0).
        }else if(strcmp(topic, sub_topic[1]) == 0)
        { 
            Serial2.printf("1,%s%c", str, '\0'); //skickar bil_1 distans till atmega (format: 2,255\0).
        }else if(strcmp(topic, sub_topic[2]) == 0)
        {
            Serial2.printf("2,%s%c", str, '\0'); //skickar bil_2 distans till atmega (format: 3,255\0).
        }
    }
}

//sköter anslutning till wi-fi och timeout om den inte anslutit efter 15 sekunder.
void wifi_connect(uint32_t current_time){
    
    static uint8_t time_configuration_was_started = 0;

    if(WIFI_CONNECTED){

        if (!time_configuration_was_started){ //konfiguera klockan från ntp.org.
            configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");
            time_configuration_was_started = 1;
        }

        Serial.printf("\nWiFi anslutet: ");
        Serial.println(WiFi.SSID());
        Serial2.printf("wifi_ok%c", '\0');
        wifi_connect_request = 0;
        wifi_currently_connecting = 0;
        return;
    }

    if(WiFi.getMode() != WIFI_STA) WiFi.mode(WIFI_STA);

    if(!wifi_currently_connecting){
        WiFi.begin(wifi_ssid, wifi_pass);
        wifi_currently_connecting = 1;
        wifi_connect_start_time = current_time;
        next_time_250ms = current_time + 250;
    }else if ((uint32_t)(current_time - wifi_connect_start_time) >= WIFI_CONNECT_TIMEOUT_MS){ //timeout.
        Serial.println("Wi-Fi timeout (15s) - avbryter.");
        WiFi.setAutoReconnect(false);
        wifi_shutdown(); // nollställer flaggor, stänger av radio och skickar wifi_off till AVR
        return;
    }

    wifi_print_every_250ms(current_time);
}

void wifi_print_every_250ms(uint32_t current_time){
    if ((int32_t)(current_time - next_time_250ms) >= 0){ //körs en gång per sekund.
        next_time_250ms += 250;
        Serial.printf("Ansluter till Wi-Fi.. (%s)\n", wifi_ssid);
        Serial2.printf("wifi_connecting%c", '\0'); //skicka wifi_connecting (uart)
    }
}

uint8_t distance_data_is_valid(char *str) {
    if (str[0] == '\0') return 0; //ogiltig: sträng avslutades för tidigt.

    for(uint8_t i = 0; i < 4; i++){
        if(str[i] == '\0'){
            return 1; //sträng avslutades korrekt.
        }
        if(!isdigit((uint8_t)str[i])){
            return 0; // ogiltigt: ingen siffra.
        }
    }
    return 0; //ogiltig: lämnat for loop, för lång sträng.
}

//avslutar pågående anslutningsförsök, kopplar från nätverket och stänger av wi-fi-antennen.
void wifi_shutdown(void){

    wifi_connect_request = 0;
    wifi_currently_connecting = 0;
    wifi_shutdown_request = 0;
    wifi_disconnect_request = 0;

    if(client.connected()){
        client.disconnect();
    }

    if(WIFI_CONNECTED) WiFi.disconnect(false, false);

    if(WiFi.getMode() != WIFI_OFF){
        WiFi.mode(WIFI_OFF);
    }
    Serial.printf("Wi-Fi disconnected + SHUTDOWN");
    Serial2.printf("wifi_off%c", '\0');
}

//avslutar pågående anslutningsförsök och kopplar från nätverket. (stänger inte av antennen)
void wifi_disconnect(void){

    wifi_connect_request = 0;
    wifi_currently_connecting = 0;
    wifi_shutdown_request = 0;
    wifi_disconnect_request = 0;

    if(client.connected()){ //mqtt.
        client.disconnect();
    }

    if(WIFI_CONNECTED) WiFi.disconnect(false, false);

    Serial.printf("Wi-Fi + MQTT disconnected.");
    Serial2.printf("wifi_nok%c", '\0');
}

void connect_mqtt_every_1s(uint32_t current_time){
    
    if(client.connected()) return; //redan ansluten, returnera.
    
    static uint32_t next_mqtt_reconnect = 0;

    if ((int32_t)(current_time - next_mqtt_reconnect) >= 0) { //körs var 5e sekund.
        next_mqtt_reconnect = current_time + 1000;

        Serial.print("Ansluter till MQTT..."); 

        if(client.connect("baconator", mqtt_user, mqtt_pass)) { //försök logga in till mqtt-servern.
            Serial2.printf("mqtt_ok%c", '\0');
            Serial.println("MQTT-anslutning lyckad.");
        }else{
            Serial2.printf("mqtt_nok%c", '\0');
            Serial.print("MQTT-anslutningen misslyckad, anledning: ");
            Serial.println(client.state());
        }
    }
}

void every_1s(uint32_t current_time){
    if ((int32_t)(current_time - next_time_1s) >= 0){ //körs en gång per sekund.
        next_time_1s += 1000;
        led_blink();
    }
}

void read_and_send_battery_status_over_uart_every_60s(uint32_t current_time){
    if ((int32_t)(current_time - next_time_60s) >= 0){ //körs en gång per 60s.
        next_time_60s += 60000;
        
        uint16_t battery_voltage_mv = (uint16_t)(analogReadMilliVolts(VBAT_GPIO) * 2); // x2 pga spänningsdelningen halverar värdet innan det når adc-pinnen.

        if(battery_voltage_mv < 3400){ //3.4 volt.
            Serial2.printf("b_empty%c", '\0');
        }else if (battery_voltage_mv < 3650){ //3.65 volt.
            Serial2.printf("b_quarter%c", '\0');
        }else if(battery_voltage_mv < 3900){ //3.9 volt.
            Serial2.printf("b_half%c", '\0');
        }else{
            Serial2.printf("b_full%c", '\0'); //över 3.0 volt.
        }
        Serial.printf("battery: %u", battery_voltage_mv); //debug
    }
}

void read_and_send_usb_status_over_uart_every_500ms(uint32_t current_time){
    if ((int32_t)(current_time - next_time_500ms) >= 0){ //körs en gång per 500ms.
        next_time_500ms += 500;

        static uint8_t previous_usb_state = 255;
        static uint8_t usb_state = 0;
        
        uint16_t usb_voltage_mv = (uint16_t)(analogReadMilliVolts(VBUS_GPIO) * 2); // x2 pga spänningsdelningen halverar värdet innan det når adc-pinnen.

        if(usb_voltage_mv > 1200){ //större än 1.2V, usb är isatt.
            usb_state = 1;
        }
        else{
            usb_state = 0;
        }

        if(previous_usb_state != usb_state){
            Serial2.printf("%s%c", usb_state ? "b_charging" : "b_notcharging" ,'\0');
            previous_usb_state = usb_state;
        }
    }
}

void uart_recieve_char(){

    if(uart_msg_cmpl) return; //gör inget 

    static uint16_t i = 0;
    char ch = (char)Serial2.read();

    if (ch == '\n' || ch == '\0'){
        uart_cmd[i] = '\0';
        i = 0;
        uart_msg_cmpl = 1;
    } else if (ch == '\r') {
        // ignorera
    } else if (i < MSG_BUFLEN - 1) {
        uart_cmd[i++] = ch;
    } else {
        Serial.println("Error: För långt meddelande.");
        i = 0;
    }
}

void setup(){
    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(115200); //utskrift på dator.
    Serial2.begin(38400, SERIAL_8N1, RX, TX); //uart.

    WiFi.mode(WIFI_OFF);

    client.setServer(mqtt_server, mqtt_port);
    client.setCallback(mqtt_callback);
}

//allt hanteras utan blockerande loopar eller delayer.
void loop(){
    uint8_t was_connecting_wifi = wifi_connect_request; //motverkar att den skickar både mqtt_ok och wifi_ok i samma ögonblick.
    uint32_t current_time = millis();

    if(WIFI_CONNECTED && client.connected()){
        client.loop();
    }
    
    handle_incoming_uart_cmds(current_time); //hanterar inkommande uart-cmds.
    handle_wifi(current_time); //hanterar wi-fi connect, disconnect, auto-reconnect...

    read_and_send_current_time_over_uart(); //skickar tiden, varje minut.
    read_and_send_battery_status_over_uart_every_60s(current_time);
    read_and_send_usb_status_over_uart_every_500ms(current_time);
    
    if(WIFI_CONNECTED && !was_connecting_wifi){
        connect_mqtt_every_1s(current_time); //mqtt-anslutning.
        handle_mqtt_topic_changes(); //mqtt-topicbyte.
    }

    every_1s(current_time); //blinkar lysdiod varje sekund.
    if (Serial2.available()) uart_recieve_char(); //anropas varje gång ett UART-tecken tas emot.
}

//kollar om minuten har slagit om och skickar då klockslaget över uart.
void read_and_send_current_time_over_uart(void) {
    static int last_minute = 255; //255 så den garanterat skickar första gången.
    struct tm timeinfo; //struct som håller tiden (timme, minut, sekund).

    if (!getLocalTime(&timeinfo, 0)) return; //försök hämta tiden till timeinfo. returnerar 0 om den är osynkad (innan 2016)

    if (timeinfo.tm_min != last_minute) { //kolla om det blivit en ny minut sen sist.
        last_minute = timeinfo.tm_min; //uppdatera sparade minuten.
        Serial2.printf("t%02d:%02d%c", timeinfo.tm_hour, timeinfo.tm_min, '\0'); //skicka tiden över uart (format: t14:05\0).
    }
}

void handle_mqtt_topic_changes(void){
    static uint8_t has_subscribed = 0;
    static uint8_t active_topic = 0;

    if(!client.connected()){
        has_subscribed = 0;
        return;
    }

    if(topic_selection >= 3) return;

    //om vi redan prenumererar på rätt bil: gör inget
    if(has_subscribed && topic_selection == active_topic) return;

    //om topic bytts: avsluta gammal prenumeration.
    if(has_subscribed && topic_selection != active_topic){
        client.unsubscribe(sub_topic[active_topic]);
    }

    client.subscribe(sub_topic[topic_selection]); //prenumererar på vald topic (car1,car2 eller car3).
    active_topic = topic_selection;
    has_subscribed = 1;
}

void handle_incoming_uart_cmds(uint32_t current_time){
    if (uart_msg_cmpl){ // om ett kommando tagits emot.

        if(!strcmp(uart_cmd, "wifi_connect")){
            wifi_connect_request = 1;
            WiFi.setAutoReconnect(true);
        }else if(!strcmp(uart_cmd, "wifi_shutdown")){
            wifi_shutdown_request = 1;
            WiFi.setAutoReconnect(false);
        }else if(!strcmp(uart_cmd, "wifi_disconnect")){
            wifi_disconnect_request = 1;
            WiFi.setAutoReconnect(false);
        }else if(!strcmp(uart_cmd, "car1")){
            topic_selection = 0;
        }else if(!strcmp(uart_cmd, "car2")){
            topic_selection = 1;
        }else if(!strcmp(uart_cmd, "car3")){
            topic_selection = 2;
        }else
        {
            if(adc_data_is_valid() && WiFi.status() == WL_CONNECTED && client.connected() ){ //kolla om giltig joystick/tuta/tank-data kommit över uart.
                client.publish(pub_topic[topic_selection], uart_cmd);
            }
        }

        //debug
        //Serial.printf("rx:%s v:%u w:%d m:%d t:%u\n", uart_cmd,adc_data_is_valid(),WiFi.status() == WL_CONNECTED,client.connected(),topic_selection);

        uart_msg_cmpl = 0;
    }
}

//kollar att formatet stämmer med x,y,k,t\0. 
//returnerar 1 om det stämmer, 0 om formatet är ogiltigt.
uint8_t adc_data_is_valid(void){

    unsigned char c = uart_cmd[0]; 
    uint8_t commas_count = 0;
    
    if(c != '0' && c != '1' && (c != '-')){
        return 0; //ogiltigt: första tecknet ska vara 0, 1, eller minus.
    }

    for(int i = 0; i < 16; i++){
        c = uart_cmd[i]; 

        if(c == '\0' && i < 13){
            return 0; // ogiltigt: '\0' kom för tidigt.
        }

        if(!isdigit(c) && c != ',' && c != '.' && c != '-' && c != '\0'){
            return 0; // ogiltigt: upptäckte fel tecken någonstans i strängen.
        }

        if(i == 15 && c != '\0'){
            return 0; // ogiltigt: '\0' hittades aldrig.
        }

        if(c == ',') commas_count++;

        if(commas_count > 3) return 0; // ogiltigt: för många kommatecken i strängen.

        if(c == '\0'){
            if(i >= 13 && i <= 15 && commas_count == 3) return 1; // korrekt: strängen har avslutats på rätt index, med rätt antal kommatecken.
            else return 0; //ogiltigt: sträng avslutats på fel index eller för få kommatecken.
        }
    }
    return 0; 
}

/*
void split_adc_string_into_4_strings(char four_strings[4][6]){
    uint8_t char_count = 0;
    
    for(uint8_t j = 0; j < 4; j++)
    {
        for(uint8_t i = 0; i < 6; i++)
        {
            if(uart_cmd[char_count] == ',' || i >= 5){
                four_strings[j][i] = '\0';
                char_count++;
                break;
            }else if(uart_cmd[char_count] == '\0'){
                four_strings[j][i] = '\0';
                return;
            }
            else{
                four_strings[j][i] = uart_cmd[char_count];
            }
            char_count++;
        }
    }
}
*/

void handle_wifi(uint32_t current_time) {
    static uint8_t previous_wifi_state = 0;

    if (wifi_shutdown_request){
        wifi_shutdown();
        previous_wifi_state = 0;
    }else if (wifi_disconnect_request){
        wifi_disconnect();
        previous_wifi_state = 0;
    }else if (wifi_connect_request){
        wifi_connect(current_time);
        previous_wifi_state = WIFI_CONNECTED;
    }else{
        //här hanteras tappad wifi-anslutning.
        uint8_t wifi_state = (WiFi.status() == WL_CONNECTED);

        if (previous_wifi_state && !wifi_state){ //om den tidigare var ansluten men nu tappade wifi: uppdatera avr om statusen.
            Serial2.printf("wifi_nok%c", '\0');
            Serial.println("WiFi tappades!");
        }
        previous_wifi_state = wifi_state;
    }
}