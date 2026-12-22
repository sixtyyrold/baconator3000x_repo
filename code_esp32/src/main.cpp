#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define MSG_BUFLEN 64
uint32_t next_time_1s = 1000;
uint8_t uart_msg_cmpl = 0;
char uart_msg[MSG_BUFLEN];
char msg[MSG_BUFLEN];

const char* mqtt_server = "";
const int   mqtt_port   = 1883;
const char* mqtt_user   = "";
const char* mqtt_pass   = "";

//mqtt topics
const char* topic_sub = "esp32_sub";   // Lyssnar på kommandon TILL AVR
const char* topic_pub   = "esp32_pub"; //topic för att publicera ina-värden.

void every_1s(void);
void led_blink(void);
void uart2_recieve_char(void);
void wifi_init(void);
void mqtt_callback(char* topic, byte* payload, unsigned int length);
void connect_mqtt(void);

WiFiClient espClient; //wifi-objekt.
PubSubClient client(espClient); //skapar mqtt-klienten.

void led_blink(void) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); //togglar.
}


void mqtt_callback(char* topic, uint8_t* uart_cmd, unsigned int length) { // Körs automatiskt när ett helt meddelande tagits emot på MQTT-topicen
    char cmd[MSG_BUFLEN];

    if (length >= MSG_BUFLEN) { // Begränsa längden så att meddelandet ryms i bufferten
        length = MSG_BUFLEN - 1;
    }

    memcpy(cmd, uart_cmd, length); // Kopiera över tecknen till char textsträng och avsluta med '\0', för att sedan kunna använda serial.print.
    cmd[length] = '\0';

    Serial.print("Mqtt meddelande till AVR: ");
    Serial.println(cmd);
    Serial2.println(cmd);
}

void wifi_init(void){
    Serial.print("Ansluter till wifi med SSID: ");
    Serial.println("");
    WiFi.mode(WIFI_STA); //aktiverar hårdvaran för wi-fi och sätter klientläge (kan ansluta till nätverk, men agerar ingen egen router).
    WiFi.begin("", ""); //anslut med ssid och lösen.

    while (WiFi.status() != WL_CONNECTED){
        delay(250);
        Serial.println("Ansluter... ");

    Serial.println("\nWiFi anslutet! IP: ");
    Serial.println(WiFi.localIP());
    }
}

void connect_mqtt(void) { 
    static uint32_t next_mqtt_reconnect = 0;

    uint32_t current_time = millis();
    if ((int32_t)(current_time - next_mqtt_reconnect) >= 0) { //körs var 5e sekund.
        next_mqtt_reconnect = current_time + 5000;

        Serial.print("Ansluter till MQTT..."); 

        if (client.connect("client_id_3310", mqtt_user, mqtt_pass)) { //försök logga in mqtt-servern.
            Serial.println(" OK!");
            client.subscribe(topic_sub); // Börja prenumerera om anslutningen lyckats.
        }else{
            Serial.print(" Felkod: ");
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

    if (ch == '\n'){
        uart_msg[i] = '\0';
        i = 0;
        uart_msg_cmpl = 1;
    } else if (ch == '\r') {
        // ignorera
    } else if (i < MSG_BUFLEN - 1) {
        uart_msg[i++] = ch;
    } else {
        Serial.println("Error: För långt meddelande.");
        i = 0;
    }
}

void setup(){

    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(115200); //utskrift på dator.
    Serial2.begin(38400, SERIAL_8N1, RX, TX); //uart.

    wifi_init();

    client.setServer(mqtt_server, mqtt_port);
    client.setCallback(mqtt_callback);
}

void loop() {

    if(WiFi.status() == WL_CONNECTED){ //om wifi är aktiverat:
        if (!client.connected()) { //om den tappar mqtt-anslutning:
            connect_mqtt();
        } else {
            client.loop(); //kollar om mqtt-broker har något nytt meddelande och triggar isf callback.
        }  
    }

    uint32_t time = millis();
    if ((int32_t)(time - next_time_1s) >= 0) {
        next_time_1s += 1000;
        every_1s();
    }

    if (uart_msg_cmpl){ //anropas om ett radbyte tagits emot.
        Serial.print("Mottaget: ");
        Serial.println((char *)uart_msg); //printar ut mottagen uart-sträng i konsolen.
        
        if (client.connected()) client.publish(topic_pub, uart_msg); //skickar strängen till mqtt, men bara om den är ansluten.

        uart_msg_cmpl = 0;
    }

    if (Serial2.available()){ //rx har fått ett tecken.
        uart2_recieve_char(); //anropas om ett teckeinn tagits emot.
    }
}