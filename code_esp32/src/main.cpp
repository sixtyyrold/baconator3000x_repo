#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <strings.h>

#define MSG_BUFLEN 64
uint32_t next_time_1s = 1000;
uint32_t next_time_250ms = 250;
uint8_t uart_msg_cmpl = 0;
char uart_cmd[MSG_BUFLEN];
char msg[MSG_BUFLEN];

const char* mqtt_server = "";
const int   mqtt_port   = 1883;
const char* mqtt_user   = "";
const char* mqtt_pass   = "";

const char* wifi_ssid = "notram";
const char* wifi_pass = "dotram";

//topics för läsa distansvärde från angiven bil.
const char* topic_d1 = "d1";
const char* topic_d2 = "d2";
const char* topic_d3 = "d3";

//topics för publicera joystick-värde till angiven bil.
const char* topic_pub   = "esp32_pub"; //skickar joystick-värden.

uint8_t wifi_shutdown_request = 0;
uint8_t wifi_connect_request = 0;
uint8_t wifi_currently_connecting = 0;
uint8_t wifi_disconnect_request = 0;


void every_1s(uint32_t current_time);
void led_blink(void);
void uart2_recieve_char(void);
void wifi_connect(uint32_t current_time);
void mqtt_callback(char* topic, byte* payload, unsigned int length);
void connect_mqtt(void);
void handle_uart_cmds(uint32_t current_time);
void handle_wifi(uint32_t current_time);
void wifi_shutdown(void);
void wifi_disconnect(void);
void wifi_print_every_250ms(uint32_t current_time);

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

    //kolla vilken topic (vilken bil) meddelandet kommer från och skicka strängen över uart.
    if(strcmp(topic, topic_d1) == 0){
        Serial2.printf("1,%s%c", str, '\0'); //skickar bil_1 distans till atmega (format: 1,255\0).
    }else if(strcmp(topic, topic_d2) == 0){ 
        Serial2.printf("2,%s%c", str, '\0'); //skickar bil_1 distans till atmega (format: 2,255\0).
    }else if(strcmp(topic, topic_d3) == 0){
        Serial2.printf("3,%s%c", str, '\0'); //skickar bil_1 distans till atmega (format: 3,255\0).
    }else{
        Serial.print("topic_invalid");
        Serial2.print("topic_invalid");
    }
}

void wifi_connect(uint32_t current_time){
    
    if((WiFi.status() == WL_CONNECTED)){ //anslutning lyckats.
        Serial.print("\nWiFi anslutet. IP: ");
        Serial.println(WiFi.localIP());
        Serial2.printf("wifi_ok%c", '\0'); //skicka wifi_ok (uart)
        wifi_connect_request = 0;
        wifi_currently_connecting = 0;
    }else{//misslyckades eller ansluter fortfarande:

    if(WiFi.getMode() != WIFI_STA) WiFi.mode(WIFI_STA); //aktivera wi-fi med STA-läge.

    if(!wifi_currently_connecting){ //försök ansluta, bara en gång.
        WiFi.begin(wifi_ssid, wifi_pass); //anslut med ssid och lösen.
        wifi_currently_connecting = 1;
        next_time_250ms = current_time + 250;
    }

    wifi_print_every_250ms(current_time);

    }
}

void wifi_print_every_250ms(uint32_t current_time){
    if ((int32_t)(current_time - next_time_250ms) >= 0){ //körs en gång per sekund.
        next_time_250ms += 250;
        Serial.printf("Ansluter till Wi-Fi.. (%s)\n", wifi_ssid);
        Serial2.printf("wifi_nok%c", '\0'); //skicka wifi_nok (uart)
    }
}

void wifi_shutdown(void){

    if(client.connected()){
        client.disconnect();
    }

    if(WiFi.status() == WL_CONNECTED) WiFi.disconnect(false, false);

    if(WiFi.getMode() != WIFI_OFF){
        WiFi.mode(WIFI_OFF);
    }
    Serial.printf("Wi-Fi disconnected + SHUTDOWN");
    Serial2.printf("wifi_off%c", '\0');
}

void wifi_disconnect(void){

    if(client.connected()){ //mqtt.
        client.disconnect();
    }

    if(WiFi.status() == WL_CONNECTED) WiFi.disconnect(false, false);

    Serial.printf("Wi-Fi + MQTT disconnected.");
    Serial2.printf("wifi_dc%c", '\0');
}

void connect_mqtt(void){
    static uint32_t next_mqtt_reconnect = 0;

    uint32_t current_time = millis();
    if ((int32_t)(current_time - next_mqtt_reconnect) >= 0) { //körs var 5e sekund.
        next_mqtt_reconnect = current_time + 5000;

        Serial.print("Ansluter till MQTT..."); 

        if (client.connect("baconator", mqtt_user, mqtt_pass)) { //försök logga in mqtt-servern.
            Serial.println(" OK!");
            client.subscribe(topic_d1); // Börja prenumerera om anslutningen lyckats.
        }else{
            Serial.print("Felkod: ");
            Serial.println(client.state());
        }
    }
}

void every_1s(uint32_t current_time){
    if ((int32_t)(current_time - next_time_1s) >= 0){ //körs en gång per sekund.
        next_time_1s += 1000;
        led_blink();
        Serial2.printf("tjaAvr.\n"); //uart.
    }
}

void uart2_recieve_char(){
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

    client.setServer(mqtt_server, mqtt_port);
    client.setCallback(mqtt_callback);
}

void loop(){

    uint32_t current_time = millis();
    
    handle_uart_cmds(current_time);
    handle_wifi(current_time); //hanterar connect, disconnect och reconnect av wi-fi.

    every_1s(current_time); //anropas varje sekund.
    if (Serial2.available()) uart2_recieve_char(); //anropas varje gång ett UART-tecken tas emot.
}

void handle_uart_cmds(uint32_t current_time){
    if (uart_msg_cmpl){ //anropas om ett kommando tagits emot.

        if(WiFi.status() != WL_CONNECTED && wifi_connect_request == 0){//om wi-fi inte är anslutet, ignorera alla kommandon som inte är wifi_start.
            
            if(strcmp(uart_cmd, "wifi_start") == 0){
                wifi_shutdown_request = 0;
                wifi_disconnect_request = 0;
                wifi_connect_request = 1;
            }
        
        }
        else{
            if(strcmp(uart_cmd, "wifi_stop") == 0){
                wifi_shutdown_request = 1;
            }

            if(strcmp(uart_cmd, "wifi_disconnect") == 0){
                wifi_disconnect_request = 1;
            }

        }
        uart_msg_cmpl = 0;
    }
}

void handle_wifi(uint32_t current_time){


    if(wifi_shutdown_request){
        wifi_shutdown();
        wifi_connect_request = 0;
        wifi_currently_connecting = 0;
        wifi_shutdown_request = 0;
    }else if(wifi_disconnect_request){
        wifi_disconnect();
        wifi_connect_request = 0;
        wifi_currently_connecting = 0;
        wifi_disconnect_request = 0;
    }else if(wifi_connect_request){
        wifi_connect(current_time);
    }

    //hantera reconnect.

}