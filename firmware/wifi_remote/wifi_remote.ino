// Wi-Fi ile uzaktan kumanda (WebServer) + ileri giderken 20 cm engel koruması.
// Kullanım: secrets.h içine Wi-Fi bilgilerini yaz, yükle, seri monitörde çıkan
// adresi telefonun tarayıcısında aç.
#include <WiFi.h>
#include <WebServer.h>
#include "secrets.h"

#define TRIG 12
#define ECHO 34
#define ENA_ENB 32
#define IN1 25
#define IN2 26
#define IN3 27
#define IN4 33

WebServer server(80);
char komut = 's';
unsigned long sonKomut = 0;

float mesafeOku() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long sure = pulseIn(ECHO, HIGH, 30000);
  if (sure == 0) return -1;
  return sure * 0.0343 / 2.0;
}

void motor(int a, int b, int c, int d) {
  digitalWrite(IN1, a); digitalWrite(IN2, b);
  digitalWrite(IN3, c); digitalWrite(IN4, d);
}

void uygula() {
  if (komut == 'f') {
    float cm = mesafeOku();
    if (cm < 0 || cm < 20) motor(0, 0, 0, 0);
    else motor(1, 0, 1, 0);
  }
  else if (komut == 'b') motor(0, 1, 0, 1);
  else if (komut == 'l') motor(0, 1, 1, 0);
  else if (komut == 'r') motor(1, 0, 0, 1);
  else motor(0, 0, 0, 0);
}

const char SAYFA[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body{font-family:sans-serif;text-align:center;margin-top:20px;user-select:none}
button{width:90px;height:90px;font-size:28px;margin:6px;border-radius:16px;border:0;background:#ddd}
button:active{background:#8c8}
</style></head><body>
<h2>O20 Arac</h2>
<div><button id="f">&#9650;</button></div>
<div><button id="l">&#9664;</button><button id="s">&#9632;</button><button id="r">&#9654;</button></div>
<div><button id="b">&#9660;</button></div>
<script>
let t=null;
function gonder(d){fetch('/k?d='+d);}
function bas(d){gonder(d);clearInterval(t);t=setInterval(()=>gonder(d),300);}
function birak(){clearInterval(t);gonder('s');}
for(const id of ['f','b','l','r']){
  const e=document.getElementById(id);
  e.addEventListener('touchstart',ev=>{ev.preventDefault();bas(id);});
  e.addEventListener('touchend',birak);
  e.addEventListener('mousedown',()=>bas(id));
  e.addEventListener('mouseup',birak);
}
document.getElementById('s').onclick=()=>gonder('s');
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(ENA_ENB, OUTPUT);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  digitalWrite(ENA_ENB, HIGH);
  motor(0, 0, 0, 0);

  WiFi.begin(WIFI_SSID, WIFI_SIFRE);
  Serial.print("Baglaniyor");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Adres: http://");
  Serial.println(WiFi.localIP());

  server.on("/", []() { server.send_P(200, "text/html", SAYFA); });
  server.on("/k", []() {
    String d = server.arg("d");
    if (d.length() > 0) komut = d[0];
    sonKomut = millis();
    server.send(200, "text/plain", "ok");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  // 600 ms komut gelmezse dur (bağlantı koparsa araç kaçmasın)
  if (millis() - sonKomut > 600) komut = 's';
  uygula();
}
