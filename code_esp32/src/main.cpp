#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <strings.h>

#define MSG_BUFLEN 64
uint32_t next_time_1s = 1000;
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

void every_1s(void);
void led_blink(void);
void uart2_recieve_char(void);
void wifi_connect(void);
void mqtt_callback(char* topic, byte* payload, unsigned int length);
void connect_mqtt(void);
void handle_uart_cmds(void);
void handle_wifi(void);
void wifi_turnoff(void);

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
        Serial2.printf("1%s%c", str, '\0');
    }else if(strcmp(topic, topic_d2) == 0){
        Serial2.printf("2%s%c", str, '\0');
    }else if(strcmp(topic, topic_d3) == 0){
        Serial2.printf("3%s%c", str, '\0');
    }else{
        Serial.print("unkn topic");//terminalutskrift. ogiltig topic.
        Serial2.print("unkn topic");//uart-tx. ogiltig topic.
    }
}

void wifi_connect(void){
    if(WiFi.getMode() != WIFI_STA){
        WiFi.mode(WIFI_STA); //aktivera wi-fi med STA-läge.
    }

    if(WiFi.status() == WL_CONNECTED) return; //om wi-fi redan är anslutet: returnera.

    WiFi.begin(wifi_ssid, wifi_pass); //anslut med ssid och lösen.

    while ((WiFi.status() != WL_CONNECTED)){
        delay(250);
        Serial.printf("Ansluter till Wi-Fi.. (%s)\n", wifi_ssid);
        Serial2.printf("wifi_nok%c", '\0'); //skicka wifi NOK (uart)
    }
    Serial.printf("\nWiFi anslutet. IP: %s\n", WiFi.localIP());
    Serial2.printf("wifi_ok%c", '\0'); //skicka wifi OK (uart)
}

void wifi_turnoff(void){
    WiFi.mode(WIFI_OFF);
    while (((WiFi.getMode() != WIFI_OFF ))){
        delay(250);
        Serial.println("Stänger av Wi-Fi...");
    }
    Serial.printf("Wi-Fi stängdes av.");
    Serial2.printf("wifi_off%c", '\0');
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

void every_1s(){ //anropas varje sekund.
    led_blink();
    Serial2.printf("tjaAvr.\n");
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

if (Serial2.available()) uart2_recieve_char(); //anropas varje gång ett UART-tecken tas emot.
    
    handle_uart_cmds();

    //görs en gång varje sekund.
    uint32_t time = millis();
    if ((int32_t)(time - next_time_1s) >= 0) {
        next_time_1s += 1000;
        every_1s();
    }
}

void handle_uart_cmds(void){
    if (uart_msg_cmpl){ //anropas om ett kommando tagits emot.

        if(WiFi.status() != WL_CONNECTED){//om wi-fi inte är anslutet, ignorera alla kommandon som inte är wifi_start.
            
            if(strcmp(uart_cmd, "wifi_start")){
                wifi_connect();
            }
        
        }
        else{

            if(strcmp(uart_cmd, "wifi_stop")){
                wifi_turnoff();
            }

            if(strcmp(uart_cmd, "wifi_start")){
                wifi_connect();
            }


        }
        uart_msg_cmpl = 0;
    }
}

void handle_wifi(void){

    if(WiFi.status() == WL_CONNECTED){ //om wifi är anslutet:
        if (!client.connected()){ //om den tappar mqtt-anslutning:
            connect_mqtt();
        } else{
            client.loop(); //kollar om mqtt-broker har något nytt meddelande och triggar isf callback.
        }  
    }
}