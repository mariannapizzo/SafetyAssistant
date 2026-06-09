#include <OneWire.h> // Per il sensore di temperatura 
#include <Wire.h> //Per il sensore di frequenza cardica
#include <DallasTemperature.h> // // Per il sensore di temperatura
#include <Adafruit_BMP085.h> // Per il sensore di pressione atmosferica
#include <base64.h> //Per gestire l'invio della mail
#include <ESP8266WiFi.h> //Per gestire la connessione internet
#include "Timer.h" //Per temporizzare le letture della temperatura corporea e il controllo della frequenza cardica
#include "MAX30105.h" //Per il sensore di frequenza cardica
#include "heartRate.h" //Per il sensore di frequenza cardica
#include <Adafruit_SSD1306.h> //Per l'OLED
#include <Adafruit_GFX.h> //Per l'OLED
#include <SPI.h> //Per l'OLED

//Definisco delle costanti che rappresentano la dimensione dell'OLED
#define SCREEN_WIDTH 128 //OLED larghezza del display in pixel
#define SCREEN_HEIGHT 64 //OLED aletzza del display in pixel

// Dichiarazione per un display SSD1306 connesso tramite I2C
#define OLED_RESET  LED_BUILTIN //Per la scheda ESP8266
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//Per fare il grafico della frequenza cardiaca
bool Redraw4=true;

//Sensore di frequenza cardiaca con indirizzo 0x57
MAX30105 particleSensor; 

//sensore di Temperatura DS18B20
// Il filo dei dati di questo sensore è collegato al PIN D3
#define ONE_WIRE_BUS D3 //serve per gestire la comunicazione questo oggetto
// Impostiamo un'istanza oneWire instance per comunicare con un device OneWire (non solo il sensore di temperatura della Dallas)
OneWire oneWire(ONE_WIRE_BUS); 
// Passiamo il nostro OneWire reference al costruttore della classe 
DallasTemperature temp(&oneWire); //passo per reference con &

//Sensore per la pressione atmosferica
Adafruit_BMP085 bmp;

//Per la rilevazione della frequenza cardiaca 
int beatAvgCal=0; //Qui registriamo il valore di calibrazione
int beatAvgRead=0;//Qui registriamo il valore letto
int HRH_rel=0; //A 1 se la frequenza cardiaca è troppo elevata
int HRL_rel=0 ;//A 1 se la frequenza cardiaca è troppo bassa
const int th_hr_valid=40; //Soglia per evitare letture anomale 

//Timer per la frequenza cardiaca
Timer hr_timer= Timer(); 
int hr_interval = 5400000; //Timer che conta fino a 90min
const int th_sample= 102; //In 90 minuti ci sono circa 154 letture della frequenza cardiaca, dunque prendiamo una soglia dei 2/3
//Se la frequenza cardiaca rilevata sfora per più di 2/3 del numero di campioni allora mandiamo l'allarme. 
const int hr_max= 150; //Soglia per rilevare battito cardiaco troppo elevato
const int hr_min=50;  //Soglia per rilevare battito cardiaco troppo basso
int hrA_high=0; //Contatore per rilevare battito cardiaco troppo elevato
int hrA_low=0;  //Contatore per rilevare battito cardiaco troppo basso

// Per il timer della temperatura
Timer timer= Timer(); //Chiamo il costruttore della classe Timer
int temperature_interval = 3000; //facciamo la rilevazione della temperatura ogni 30s=30000
//La soglia di temperatura delle estremità (per la quale si rileva la febbre)
// Varia in base alla temperatura dell'ambiente
//In autunno/inverno con una temperatura ambientale di circa 20°C il soggetto con febbre a 38°C dovrebbe avere una temperatura delle estremità
//di circa 30°C, mentre per le stagioni più calde, supponendo una temperatura ambientale di circa 30°C, il soggetto con febbre a 38°C dovrebbe 
//avere una temperatura delle dita di 36°C 
const float th=38.00; //Soglia a cui dico che il soggetto ha la febbre, per Genova in questi giorni potrebbe andare bene
//const float th=30.00; //Soglia a cui dico che il soggetto ha la febbre, per zone più fresche

//Per l'array delle temperature
const int ARRAY_TEMP_SIZE = 60;//con un periodo di campionamento di 30s con questa dimensione di array si misura la temperatura ogni mezz'ora
float temperatures[ARRAY_TEMP_SIZE]; //array dove mettiamo le temperature
int number_temp=0; // è l'indice dell'array delle temperature
float tempAvg=0; //Qui registriamo la temperatura media
int fever=0; //E' a 1 se ho la febbre
int sentFever=0; //Ci permette di sapere se la mail di avviso è già stata mandata

//Per la calibrazione del sensore per la pressione atmosferica
float heightAvg=0; //Dove registriamo il valore di calibrazione
//Per la rilevazione dell'altitudine
int measure_num=0; //Tiene il conto della letture
int fall_rel=0; //A 1 se è stata rilevata una caduta
int getup_rel=0; //A 1 se il soggetto si è alzato
const int  n_cal=7; //Ricalibro ogni 7 misure
float altitudeAvg[n_cal]; //Array dove metto le letture delle altitudini
const float th_fall=0.70; //Questa è la soglia che mi permette di rilevare le cadute, funziona a qualunque altitudine mi trovi ed è comprovata dall'antropometria
const float th_rise=0.60; //Questa è la soglia che mi permette di rilevare il rialzarsi

//Bottone
int ButtonState=0;

//Informazioni per l'invio delle mail
//const char* _ssid = "UNO_EFF489"; //Nome della rete Wi-Fi
const char* _ssid = "AndroidAP"; //Nome della rete Wi-Fi
//const char* _password = "96DFC09584"; //Password della rete Wi-Fi
const char* _password = "uujw8333"; //Password della rete Wi-Fi
const char* _GMailServer = "smtp.gmail.com"; 
const char* _mailUser = "progettomvesp8266@gmail.com"; //Account Gmail del device
const char* _mailPassword = "Esp6628psE"; //Password dell'account Gmail
int codemail=0; //Codice della mail da inviare, che ne definisce le specifiche
int alreadySent=0; // Mi dice se la mail di richiesta di aiuto è già stata mandata impedendo l'invio di multiple mail

 const char* ssid = _ssid;
 const char* fingerprint = "289509731da223e5218031c38108dc5d014e829b"; // Per smtp.gmail.com
 WiFiClientSecure client;

//Timer per resettare dopo un giorno
Timer dailyTimer= Timer();
int dayTime=86400000; //ms in un giorno

// Precedenti dichiarazioni delle funzioni
byte response();
byte sendEmail();

void setup()
{
   //Buzzer 
   pinMode(12,OUTPUT); //Il buzzer è collegato al pin D6 ovvero il 12 per la scheda ESP8266
    
  // Apriamo la porta seriale
  //Serial.begin(9600);

  //Inizializzo il tempo del timer
  dailyTimer.set(dayTime);

  //Inizializzazione del display
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // L'indirizzo del display 128x64 è 0x3C 
  for(;;); // Non procede
  }
  display.display();
  delay(500);
  display.clearDisplay();
  
  //Sensore di Temperatura
  temp.begin(); //Inizializziamo correttamente il sensore di temperatura
  
  //Parte il timer del sensore di temperatura
  timer.set(temperature_interval); //Il timer della temperatura scatta ogni 30s

  //Sensore di pressione atmosferica
  if (!bmp.begin()) {
    display.clearDisplay();   //Ripulisco l'OLED
    display.setTextColor( WHITE);   //Setto il colore del testo a "bianco"
    display.setTextSize(2);   //Setto dimensione del testo
    display.setCursor(0, 0);    //Posiziono il cursore in alto a sinistra nel punto X=0 e Y=0
    display.print("Sensore di pressione atmosferica non trovato!");
    display.display();
    delay(5000);
    display.clearDisplay();
  while (1) {}
  }

  //Bottone di emergenza
  pinMode(D5, INPUT); //Il bottone è attaccato al PIN D5 (14)
  attachInterrupt (digitalPinToInterrupt(14), ButtonRead , RISING);//attacco l'interrupt al D5
 
  //Connessione al Wi-Fi
   WiFi.begin(_ssid, _password);
   while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    display.clearDisplay();   
    display.setTextColor( WHITE);   
    display.setTextSize(2);   
    display.setCursor(0, 0);    
    display.print("Sto cercando il Wi-Fi!");
    display.display();
    delay(500);
    display.clearDisplay();
  }

 if (WiFi.status() != WL_CONNECTED) {
  display.clearDisplay();   
  display.setTextColor( WHITE);   
  display.setCursor(0, 0);    
  display.print("Non sono connesso al Wi-Fi!");
  display.display();
  delay(2000);
  display.clearDisplay();
 }

  //Calibrazione del sensore di pressione atmosferica
 calibration(); //Funzione che fa una media dei campioni per avere un misura più accurata


  //Inizializzazione del sensore di frequenza cardiaca
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST, 0x57)){ //Usa la porta I2C di default
    display.clearDisplay();  
    display.setTextColor( WHITE);   
    display.setTextSize(2);   
    display.setCursor(0, 0);    
    display.print("Non trovo il sensore di frequenza cardiaca!");
    display.display();
    delay(5000);
    display.clearDisplay();
    while (1);
  }
display.clearDisplay();   
display.setTextColor( WHITE);   
display.setTextSize(2);   
display.setCursor(0, 0);    
display.print("Indossa il dispositivo!");
display.display();
delay(500);
display.clearDisplay();
 
particleSensor.setup(); //Configura il sensore con le impostazioni di default. Con frequenza di acquisizione impostata a 50 Hz
particleSensor.setPulseAmplitudeRed(0x0A); //Accende il LED rosso per indicare che il sensore funziona
particleSensor.setPulseAmplitudeGreen(0); //Spegne il LED verde

while(beatAvgCal<th_hr_valid){ //Questo controlla che il sensore stia leggendo correttamente (Perchè lo deve fare solo una volta, quindi va bene anche il while)
  
    HR_calibration(); //Fa la calibrazione del sensore di frequenza cardiaca, prendendo come valore una media di diversi campioni
  }
  
hr_timer.set(hr_interval); //Parte il timer per controllare ogni 90 min la frequenza cardiaca

display.clearDisplay();   
display.setTextColor( WHITE);   
display.setTextSize(1);   
display.setCursor(20,32);  
display.print("SafetyAssistant");
display.display();
delay(500);
display.clearDisplay();
}

void loop()
{
  do { //Per leggere almeno una volta
  HR_read();
 } while (beatAvgRead<th_hr_valid); //Controlla che il sensore stia leggendo correttamente 

 //Stampa della frequenza cardiaca sull'OLED
display.clearDisplay();   
display.setTextColor( WHITE);   
display.setTextSize(2);   
display.setCursor(0, 0);    
display.print("Frequenza cardiaca:");
display.display();
display.setTextSize(2); 
display.setCursor(0, SCREEN_HEIGHT/2);    
display.print(beatAvgRead);
display.display();
delay(100);

  if (beatAvgRead>hr_max) //Controlla che il battito cardiaco non sia troppo elevato
    hrA_high++; //Aumento il contatore
  else if (beatAvgRead<hr_min) //Controlla che il battito cardiaco non sia troppo basso
    hrA_low++; //Aumento il contatore

//controlliamo il timer della frequenza cardiaca
    if (hr_timer.check()){ //Ogni 90 minuti controllamo la frequenza cardiaca
     if(hrA_high>th_sample && HRH_rel==0){ //Mandiamo la mail, facciamo suonare il buzzer e scriviamo su OLED
     codemail=5;
     sendEmail(); 
     HRH_rel=1; 
     buzzer();
     display.clearDisplay();   
     display.setTextColor( WHITE);   
     display.setTextSize(1);  
     display.setCursor(0, 0);   
     display.print("Abbiamo rilevato una frequenza cardiaca elevata negli ultimi 90 minuti.");
     display.setTextSize(1);
     display.setCursor(0, SCREEN_HEIGHT/2);  
     display.print("Misurati la pressione. Se stai male chiama il 112. ");
     display.display();
     delay(5000);
     display.clearDisplay();  
  } else if (hrA_low>th_sample && HRL_rel==0){ //Mandiamo la mail, facciamo suonare il buzzer e scriviamo su OLED
     codemail=6;
     sendEmail(); 
     HRL_rel=1; 
     buzzer();
     display.clearDisplay();  
     display.setTextColor( WHITE);  
     display.setTextSize(1);  
     display.setCursor(0, 0);    
     display.print("Abbiamo rilevato una frequenza cardiaca bassa negli ultimi 90 minuti.");
     display.setTextSize(1);
     display.setCursor(0, SCREEN_HEIGHT/2);  
     display.print("Misurati la pressione. Se stai male chiama il 112. ");
     display.display();
     delay(5000);
     display.clearDisplay(); 
  }
     hr_timer.set(hr_interval); //Facciamo ripartire il timer
     hrA_low=0; //Azzero il contatore
     hrA_high=0; //Azzero il contatore
}
 
 //Leggiamo la temperatura del soggetto quando scatta il timer
 if (timer.check()){
      if (number_temp<ARRAY_TEMP_SIZE){
        temperatureRead();                     
      } else {
        checkFever(); //Se l'array è pieno controlliamo la temperatura media
        temperatureRead();  
      }
      timer.set(temperature_interval); //Faccio ripartire il timer
  }

// Rilevazione del nuovo valore di altitudine 
  altitudeAvg[measure_num]=altitudeMeasure(); 
  
 float deltaAltitude= heightAvg-altitudeAvg[measure_num]; //Per il calcolo della caduta
 float deltaRise= altitudeAvg[measure_num]-heightAvg; //Per la rilavazione del rialzamento
 
 measure_num++; //Aggiorniamo il contatore per la misura successiva dell'altitudine
 
//Ricalibro l'altitudine ogni 7 misurazioni usando come nuovo valore di calibrazione la media delle ultime 10 misurazioni 
 if (measure_num==n_cal){
    recalibration_alt(); 
   }    
  
 if(deltaAltitude>th_fall && deltaAltitude<1.50 && fall_rel==0){//Controllo delle cadute tenendo conto che il soggetto potrebbe voler scendere al piano di sotto
     codemail=2; //Manda mail, suono il buzzer e scrivo sull'OLED
     sendEmail(); 
     fall_rel=1;
     heightAvg=altitudeAvg[measure_num-1]; //Metto come valore di riferimento quello della caduta in modo che possa essere rilevato il rialzarsi del soggetto
     measure_num=0; 
     buzzer();
     display.clearDisplay();   
     display.setTextColor( WHITE);   
     display.setTextSize(1);   
     display.setCursor(0, 0);    
     display.print("Abbiamo rilevato una caduta e avvertito i tuoi familiari.");
     display.setTextSize(1);
     display.setCursor(0, SCREEN_HEIGHT/2);  
     display.print("  Se puoi rialzati. ");
     display.display();
     delay(5000);
     display.clearDisplay();
   }    
   
  if(fall_rel==1 && deltaRise>th_rise){ //Controllo se il soggetto s sta rialzando
     getup_rel++; 
     if (getup_rel>2){ //Dopo la rilevazione di 3 misurazioni di altitudine superiori alla soglia possiamo pensare che il soggetto si sia veramente rialzato
      codemail=3;
      sendEmail();
      fall_rel=0;
      getup_rel=0;
      heightAvg=altitudeAvg[measure_num-1];//Ricalibro l'altezza al valore in piedi
      measure_num=0;
      display.clearDisplay();   
      display.setTextColor( WHITE);  
      display.setTextSize(1.9);   
      display.setCursor(0, 0);    
      display.print("Abbiamo rilevato che ti sei rialzato.");
      display.setTextSize(1.9); 
      display.setCursor(0, SCREEN_HEIGHT/2);  
      display.print("Abbiamo avvertito i tuoi familiari che ti contatteranno. ");
      display.display();
      delay(10000);
      display.clearDisplay();
      getup_rel=0; 
      }
  }
  
 if(deltaRise>1.20 && fall_rel==0){ //Se il soggetto sale al piano di sopra ricalibro l'altitudine
     heightAvg=altitudeAvg[measure_num-1];//Ricalibro l'altezza al valore al piano di sopra
   }    
 
 if (ButtonState==HIGH && alreadySent==0){ //Controllo se il bottone è stato premuto, se sì mando mail 
  codemail=1;
  sendEmail();
  display.clearDisplay();   
  display.setTextColor( WHITE);   
  display.setTextSize(1);   
  display.setCursor(0, SCREEN_HEIGHT/2);   
  display.print("Abbiamo inoltrato la tua richiesta d'aiuto");
  display.display();
  delay(10000);
  display.clearDisplay();
  }

//Dopo un giorno resettiamo le variabili in modo che possano essere mandati nuovi avvisi il giorno dopo
  if(dailyTimer.check()){
    alreadySent=0;
    fall_rel=0;
    fever=0;
    sentFever=0;
    HRL_rel=0;
    HRH_rel=0;
    dailyTimer.set(dayTime); 
   }
}

//Buzzer
void buzzer()
{
  unsigned long starting_time=millis();
  unsigned long dur=starting_time + 15000; //Facciamo suonare il buzzer per 15s
  while(millis()<dur){
    tone(12,2000,1000);//Il buzzer passivo ha una frequenza modulare tra 1000 e 5000 Hz
    delay(2000);
    tone(12,1000,1000);
    delay(2000);
 }
}

//Funzioni della Frequenza cardiaca
//Funzione per la calibrazione
void HR_calibration()
{ 
  unsigned long irValueCal=0;
  unsigned long p_irValueCal=0; //Per tenere traccia del valore precedente di IR
  const int hrCalSize =300; //Aumentare per mediare di più
  byte hrCal[hrCalSize]={0}; //Array di frequenze cardiache
  long lastBeatCal = 0; //Istante temporale al quale è arrivato l'ultimo battito cardiaco
  int hrIndexCal=0;
  int hrValCal=0;
  float beatsPerMinuteCal=0;
  long delta;
  
  while (hrIndexCal<hrCalSize){ //Riempiamo l'array delle frequenze cardiache
    irValueCal = particleSensor.getIR();
    if (irValueCal == 0) // Se è zero prendiamo il valore precedente
      irValueCal=p_irValueCal;
      
    if (irValueCal > 50000){
      if (checkForBeat(irValueCal)){ //Abbiamo mandato un battito cardiaco
        delta = millis() - lastBeatCal;
        lastBeatCal = millis();
        beatsPerMinuteCal = 60 / (delta / 1000.0);
      } else {
        beatsPerMinuteCal=0;
      }
     } else { 
        display.clearDisplay();   
        display.setTextColor( WHITE);   
        display.setTextSize(2);   
        display.setCursor(0, 0);   
        display.print("Indossa il dispositivo!");
        display.display();
        display.clearDisplay();
     }
    
    if (beatsPerMinuteCal < 220 && beatsPerMinuteCal > 20){ //Se il battito è valido
      hrCal[hrIndexCal] = (byte)beatsPerMinuteCal; //Mette questo nell'array di lettura
      hrValCal++;
    }
    hrIndexCal++;
    p_irValueCal=irValueCal; //Salvo il valore appena letto dell'IR
  } // del while....
  if (hrValCal!=0) { //Per evitare la divisione per 0
    for (int x = 0 ; x < hrCalSize ; x++)
      beatAvgCal += hrCal[x];
    beatAvgCal /= hrValCal; //Dividiamo solo per quelli diversi da 0
  }     
}
//Per la lettura
void HR_read()
{
  beatAvgRead=0; //Dove salviamo il valore letto
  const byte hrReadSize = 300; //Aumentare per mediare di più
  byte hrRead[hrReadSize]={0}; //Array di frequenze cardiache
  long lastBeatRead = 0; //Istante temporale al quale è arrivato l'ultimo battito cardiaco
  int hrIndexRead=0;
  int hrValRead=0;
  float beatsPerMinuteRead=0;
  unsigned long irValueRead=0;
  unsigned long p_irValueRead=0;
  long delta=0; 
  
  while (hrIndexRead<hrReadSize){ //Riempiamo l'array
    irValueRead = particleSensor.getIR();
    if (irValueRead == 0) // Se è 0 prendiamo il valore precedente 
      irValueRead=p_irValueRead;
      
    if (irValueRead > 50000){
      if (checkForBeat(irValueRead)){ //Abbiamo mandato un battito cardiaco
        delta = millis() - lastBeatRead;
        lastBeatRead = millis();
        beatsPerMinuteRead = 60 / (delta / 1000.0);
      } else {
        beatsPerMinuteRead=0;
      }
     } else { 
        display.clearDisplay();   //Ripulisco l'OLED
        display.setTextColor( WHITE);   //Setto il colore del testo a "bianco"
        display.setTextSize(2);   //Setto dimensione del testo
        display.setCursor(0, 0);    //Posiziono il cursore in alto a sinistra nel punto X=0 e Y=0
        display.print("Indossa il dispositivo!");
        display.display();
        display.clearDisplay();
     }
    
    if (beatsPerMinuteRead < 220 && beatsPerMinuteRead > 20){
      hrRead[hrIndexRead] = (byte)beatsPerMinuteRead; //Mette questo nell'array di lettura
      hrValRead++;
    }
    hrIndexRead++;
    p_irValueRead=irValueRead; 
  } // del while....
 if (hrValRead!=0) { //Evitiamo di dividere per 0
    for (int x = 0 ; x < hrReadSize ; x++)
    beatAvgRead += hrRead[x];
    beatAvgRead /= hrValRead; //Dividiamo solo per quelli diversi da 0
 }
 } 

//Funzione per lo storage delle temperature nell'array
void temperatureRead() 
{
  temp.requestTemperatures(); //Comanda una lettura al sensore di temperatura
  temperatures[number_temp]=temp.getTempCByIndex(0); //Facciamo la lettura
  number_temp++; 
}
void checkFever() {
  for (int i = 0 ; i < ARRAY_TEMP_SIZE ; i++){
      tempAvg += temperatures[i];      
    }  
  tempAvg /= ARRAY_TEMP_SIZE ; //Facciamo la media delle temperature contenute nell'array
  float temperatures[ARRAY_TEMP_SIZE]; //Rinizializza l'array dopo mezz'ora di acquisizioni
  number_temp=0; 
  if (tempAvg>th && sentFever==0){ //Se rileviamo per la prima volta la febbre mandiamo la mail 
    fever=1;
    codemail=4;
    sendEmail();
    sentFever=1;
    buzzer(); //Accendo il buzzer e l'OLED per segnalare l'aumento di temperatura all'utente
    display.clearDisplay();   
    display.setTextColor( WHITE);   
    display.setTextSize(1);   
    display.setCursor(0, 0);    
    display.print("Attenzione, hai la febbre a ");
    display.setTextSize(2);
    display.setCursor(0, SCREEN_HEIGHT/2);  
    display.print(tempAvg);
    display.print(" C");
    display.display();
    delay(5000);
    display.clearDisplay();   
  }
  if (tempAvg>th && sentFever==1) { //Per sapere che ha la febbre
    fever=1;
    buzzer();
    display.clearDisplay();   
    display.setTextColor( WHITE);   
    display.setTextSize(1);   
    display.setCursor(0, 0);  
    display.print("Attenzione, hai la febbre a ");
    display.setTextSize(2); 
    display.setCursor(0, SCREEN_HEIGHT/2);  
    display.print(tempAvg);
    display.print(" C");
    display.display();
    delay(5000);
    display.clearDisplay();  
  }
  if (tempAvg<th && fever==1){ //Per sapere che la febbre è scesa
    fever=0;
    buzzer();
    display.clearDisplay();   
    display.setTextColor( WHITE);  
    display.setTextSize(2);   
    display.setCursor(0, 0);    
    display.print("Non hai piu' la febbre ");
    display.display();
    delay(5000);
    display.clearDisplay();  
  }
  tempAvg=0;
}

//Calibrazione dell'altitudine
void calibration() //Calibriamo l'altitudine
{ 
  const int ARRAY_HEIGHT_SIZE = 500; //Aumentare questo per avere una maggiore media
  float heights[ARRAY_HEIGHT_SIZE]; //Array di pressioni atmosferiche 
  int indexHeight=0; //Indice dell'array
  while (indexHeight<ARRAY_HEIGHT_SIZE){ //Riempiamo l'array  
    //A basse altitudini è consigliato nei giorni di alta pressione modificare il valore passato
    //Per generalità qua è indicato il valore medio, che funziona bene a altitudini un po' più elevate
   heights[indexHeight] = bmp.readAltitude(101325);  //1013.25 hPa è il valore medio di pressione atmosferica media al livello del mare 
    delay(100);
    indexHeight++;
   }
  for (int x = 0 ; x < ARRAY_HEIGHT_SIZE ; x++){ //Faccio la media delle misure per avere una lettura più stabile
      heightAvg += heights[x]; 
    }
   heightAvg /= ARRAY_HEIGHT_SIZE;         
}

//Rilevazione dell'altitudine
float altitudeMeasure() {
  const int ARRAY_ALTITUDE_SIZE = 200; //Aumentare questo per avere una maggiore media
  float altitudes[ARRAY_ALTITUDE_SIZE]; //Array delle altitudini
  int indexAltitude=0;
  float Avg=0;
  while (indexAltitude<ARRAY_ALTITUDE_SIZE){  // Riempio l'array
   //Sempre per generalità passiamo il valore di pressione atmosferica come a riga 650
    altitudes[indexAltitude] = bmp.readAltitude(101325); 
    delay(100);
    indexAltitude++;
   }
  for (int i = 0 ; i < ARRAY_ALTITUDE_SIZE ; i++) {      
      Avg+= altitudes[i];      
    }
  Avg /= ARRAY_ALTITUDE_SIZE ;
  return Avg; //Il valore letto di altitudine è una media per stabilizzare la misura
}
//Funzione per la ricalibrazione dopo 7 misure dell'altitudine
void recalibration_alt () 
{
    float recalibration=0.00;
    for (int i = 0 ; i < n_cal ; i++){      
      recalibration+= altitudeAvg[i];      
    }
    recalibration/= n_cal ;
    heightAvg=recalibration; //Ricalibrazione dell'altezza media dopo 7 misure con la media di queste ultime
    measure_num=0; 
}

//Funzione chiamata dall'interrupt 
ICACHE_RAM_ATTR void ButtonRead(){
  ButtonState=1;// Per evitare al soggetto di dover tenere premuto il bottone
  }

//Funzione per mandare la mail
byte sendEmail(){
  if (client.connect(_GMailServer, 465) != 1) { //465 è la porta di accesso sicuro
    return 0;
  }
  if (!response())
    return 0;

  client.println("EHLO gmail.com");
  if (!response())
    return 0;
  
  client.println("auth login"); 
  if (!response())
    return 0;

  client.println(base64::encode(_mailUser)); //Mandiamo user
  if (!response())
    return 0;

  client.println(base64::encode(_mailPassword)); //Mandiamo Password
  if (!response())
    return 0;

  client.println(F("MAIL FROM: <progettomvesp8266@gmail.com>")); //Indirizzo mail del mittente, sono obbligatorie le parentesi angolate
  if (!response())
    return 0;

  client.println(F("RCPT To: <ricevitoreprogettomv@gmail.com>")); //Indirizzo mail del destinatario, sono obbligatorie le parentesi angolate
  // Ripetere questa riga sopra per ogni destinatario
  if (!response())
  return 0;

  client.println(F("DATA"));
  if (!response())
  return 0;

  client.println(F("From: progettomvesp8266@gmail.com"));
  //Ogni codice permette di specificare oggetto e corpo della mail
  //codemail=1 -> richiesta di aiuto
  //codemail=2 -> caduta
  //codemail=3 -> si è rialzato
  //codemail=4 -> febbre
  //codemail=5 -> frequenza cardiaca alta
  //codemail=6 -> frequenza cardiaca bassa
  if (codemail==1) {
    client.println(F("Subject: Richiesta di Aiuto da parte di Mario Rossi\r\n"));
    client.println(F("Mario Rossi ti ha chiesto aiuto.\n"));
    client.println(F("Recati subito presso la sua abitazione per controllare che stia bene."));
    alreadySent=1;
    }
   if(codemail==2){   
    client.println(F("Subject: Urgente! Mario Rossi è caduto. \r\n"));
    client.println(F("Abbiamo rilevato una possibile caduta di Mario Rossi.\n"));
    client.println(F("Recati subito presso la sua abitazione per controllare che stia bene."));
   }
   if(codemail==3){
    client.println(F("Subject: Falso Allarme! \r\n"));
    client.println(F("Mario si è rialzato. Chiamalo per controllare che stia bene.\n"));
   }
    if(codemail==4){
    client.println(F("Subject: Attenzione! Mario Rossi ha la febbre. \r\n"));
    client.println(F("Abbiamo monitorato la temperatura di Mario Rossi nell'ultima mezz'ora ed è risultato che ha la febbre.\n"));
    client.println(F("La temperaraura media rilevata è: "));
    client.println((tempAvg));
   }

   if(codemail==5){
    client.println(F("Subject: Attenzione! Mario Rossi ha la frequenza cardiaca alta. \r\n"));
    client.println(F("E' stata rilevata una frequenza cardiaca elevata negli ultimi 90 minuti.\n"));
    client.println(F("Contatta Mario Rossi al più presto. \n"));
   }
   if(codemail==6){
    client.println(F("Subject: Attenzione! Mario Rossi ha la frequenza cardiaca bassa. \r\n"));
    client.println(F("E' stata rilevata una frequenza cardiaca bassa negli ultimi 90 minuti.\n"));
    client.println(F("Contatta Mario Rossi al più presto. \n"));
   }
  client.println(F(".")); // Va sempre mandato questo comando per terminare la conversazione
  if (!response())
    return 0;

  client.println(F("QUIT"));
  if (!response())
    return 0;

  client.stop();
  return 1;
}

// Verifica della risposta dal server SMTP 
byte response()
{
  // Aspettare per una risposta fino a X secondi
  int loopCount = 0;
  while (!client.available()) {
    delay(1);
    loopCount++;
    // Se non si riceve niente per 10 secondi, timeout
    if (loopCount > 10000) {
      client.stop();
      return 0;
    }
  }

  // Scatta un'istanea del codice di risposta
  byte respCode = client.peek();
  while (client.available()){
        client.read();
  }

  if (respCode >= '4'){
    return 0;
  }
  return 1;
}
