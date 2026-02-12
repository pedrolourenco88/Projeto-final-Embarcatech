#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "ssd1306.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "string.h"
#include "pico/cyw43_arch.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"
#include "lwip/dns.h"
#include "lwip/init.h"
#include "pico/time.h"

#include "ws2818b.pio.h"

//Dados para o thinkspeak
#define WIFI_SSID "Bigode" // Nome da rede
#define WIFI_PASS "cavanhaque1710" // senha da rede
#define API_KEY "BMVYN2FELX5XNTTG" // api do thinkspeak
#define THINGSPEAK_SERVER "api.thingspeak.com"
#define THINGSPEAK_PORT 80

struct tcp_pcb *tcp_client_pcb;
ip_addr_t server_ip;

//pinos so botoes
#define btn_a 5
#define btn_b 6

ssd1306_t tela; // seria o equivalente ao struct dentro dessa biblioteca
//pinos para conexação com display oled
#define SDA_PIN 14
#define SCL_PIN 15

//variaveis de controle de passageiros
volatile int passenger = 0;
const int capacity_max = 35;
const int capacity_median = 30;
const int capacity_low = 20;
int autonomy = 300;         // Referencia de autonomia do onibus
uint64_t timer;              // variavel para controle do tempo
uint32_t time_transmission; // Controle de tempo para envio de informções

// pinos do led rgb
#define led_r 13
#define led_g 11 
#define led_b 12

// MATRIZ DE LEDS
// Definição do número de LEDs e pino da matriz
#define LED_COUNT 25
#define LED_PIN 7

// Definição de pixel GRB
struct pixel_t {
    uint8_t G, R, B; // Três valores de 8-bits compõem um pixel.
};
typedef struct pixel_t pixel_t;
typedef pixel_t npLED_t;    // Mudança de nome de "struct pixel_t" para "npLED_t" por clareza.
npLED_t leds[LED_COUNT];    // Declaração do buffer de pixels que formam a matriz.
PIO np_pio;                 // Variáveis para uso da máquina PIO.
uint sm;

void npInit(uint pin) {

    // Cria programa PIO.
    uint offset = pio_add_program(pio0, &ws2818b_program);
    np_pio = pio0;
  
    // Toma posse de uma máquina PIO.
    sm = pio_claim_unused_sm(np_pio, false);
    if (sm < 0) {
      np_pio = pio1;
      sm = pio_claim_unused_sm(np_pio, true); // Se nenhuma máquina estiver livre, panic!
    }
    
  // Inicia programa na máquina PIO obtida.
  ws2818b_program_init(np_pio, sm, offset, pin, 800000.f);

  // Limpa buffer de pixels.
  for (uint i = 0; i < LED_COUNT; ++i) {
    leds[i].R = 0;
    leds[i].G = 0;
    leds[i].B = 0;
  }
}

void npSetLED(const uint index, const uint8_t r, const uint8_t g, const uint8_t b) {
    leds[index].R = r;
    leds[index].G = g;
    leds[index].B = b;
}

void npClear() { // limpa a matriz de leds
    for (uint i = 0; i < LED_COUNT; ++i)
      npSetLED(i, 0, 0, 0);
}
  
void npWrite() { // Escreve cada dado de 8-bits dos pixels em sequência no buffer da máquina PIO.
    for (uint i = 0; i < LED_COUNT; ++i) {
      pio_sm_put_blocking(np_pio, sm, leds[i].G);
      pio_sm_put_blocking(np_pio, sm, leds[i].R);
      pio_sm_put_blocking(np_pio, sm, leds[i].B);
    }
    sleep_us(100); // Espera 100us, sinal de RESET do datasheet.
}

// Callback quando recebe resposta do ThingSpeak
static err_t http_recv_callback(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    if (p == NULL) {
        tcp_close(tpcb);
        return ERR_OK;
    }
    printf("Resposta do ThingSpeak: %.*s\n", p->len, (char *)p->payload);
    pbuf_free(p);
    return ERR_OK;
}

static err_t http_connected_callback(void *arg, struct tcp_pcb *tpcb, err_t err) {
    if (err != ERR_OK) {
        printf("Erro na conexão TCP\n");
        return err;
    }

    printf("Conectado ao ThingSpeak!\n");

    char request[256];
    snprintf(request, sizeof(request),
        "GET /update?api_key=%s&field1=%d&field2=%d HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Connection: close\r\n"
        "\r\n",
        API_KEY, passenger, autonomy, THINGSPEAK_SERVER);

    tcp_write(tpcb, request, strlen(request), TCP_WRITE_FLAG_COPY);
    tcp_output(tpcb);
    tcp_recv(tpcb, http_recv_callback);

    return ERR_OK;
}

// Resolver DNS e conectar ao servidor
static void dns_callback(const char *name, const ip_addr_t *ipaddr, void *callback_arg) {
    if (ipaddr) {
        printf("Endereço IP do ThingSpeak: %s\n", ipaddr_ntoa(ipaddr));
        tcp_client_pcb = tcp_new();
        tcp_connect(tcp_client_pcb, ipaddr, THINGSPEAK_PORT, http_connected_callback);
    } else {
        printf("Falha na resolução de DNS\n");
    }
}

//  FUNÇÕES USADAS
void init();                                // função para inicializar variaveis
void init_display();                        // função para iniciar o display oled
void set_led_rgb(bool r, bool g, bool b);   // Função para definir o estado dos leds
void monitor_passenger();                   // monitora a quantidade de passageiros de acordo com a quantidade e executa as funções necessárias
void cont_passenger();                      // responsavel por fazer o acionamento dos leds
void draw_display();                        // imprime no display sepre que houver uma atualização na contagem de passageiros
void simulation_battery();                  // função que simula  uma baterial, tal como se estivesse descarregando, e exibe a autonomia em km no display
//void transmission();

int main(){ // fala se dessa vez a função principal n está bonita...

    stdio_init_all();
    init();
    init_display();
    draw_display();
    npInit(LED_PIN);
    npClear();
    npWrite();

    if (cyw43_arch_init()) {
        printf("Falha ao iniciar Wi-Fi\n");
        return 1;
    }

    cyw43_arch_enable_sta_mode();
    printf("Conectando ao Wi-Fi...\n");

    if (cyw43_arch_wifi_connect_blocking(WIFI_SSID, WIFI_PASS, CYW43_AUTH_WPA2_MIXED_PSK)) {
        printf("Falha ao conectar ao Wi-Fi\n");
        return 1;
    }

    printf("Wi-Fi conectado!\n");


    time_transmission = to_ms_since_boot(get_absolute_time());  // atribui o tempo atual, tive de usar dois tipos diferentes pois aparentemente havia conflito.
    timer = time_us_64();                                       //atribui o tempo atual a variavel timer
                                                                // time_us_64() retorna o tempo em microssegundos desde a inicialização.
    while(true){
        monitor_passenger(); 
    }

}

void init(){ // iniciando os leds, e botoes como pullup
    gpio_init(btn_a);
    gpio_set_dir(btn_a, GPIO_IN);
    gpio_pull_up(btn_a);
    gpio_init(btn_b);
    gpio_set_dir(btn_b, GPIO_IN);
    gpio_pull_up(btn_b);

    gpio_init(led_r);
    gpio_set_dir(led_r, GPIO_OUT);
    gpio_init(led_g);
    gpio_set_dir(led_g, GPIO_OUT);
    gpio_init(led_b);
    gpio_set_dir(led_b, GPIO_OUT);
}

void init_display(){ //só  o básico para iniciar o oled
    i2c_init(i2c1, 40000);
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(SDA_PIN);
    gpio_pull_up(SCL_PIN);
    ssd1306_init(&tela, 128, 64, 0x3C, i2c1);
    tela.external_vcc = false;
}

void set_led_rgb(bool r, bool g, bool b){
    gpio_put(led_r, r);
    gpio_put(led_g, g);
    gpio_put(led_b, b);
}

void monitor_passenger(){
    simulation_battery();           //sempre atualiza o estado da bateria

    if(!gpio_get(btn_a)){           //caso o botao a seja pressionado ele irá executar essas funções 
        while (!gpio_get(btn_a)){   // aguarda o botão ser solto
            sleep_ms(1);
        }
        passenger++;                // e acrescenta um passageiro a mais
        cont_passenger();
        draw_display();     
    }
        else if(!gpio_get(btn_b)){ 
            while (!gpio_get(btn_b)){ // aguarda o botão ser solto
                sleep_ms(1);
            }
            passenger--;               // remove um passageiro 
            cont_passenger();
            draw_display();
        }
}

void cont_passenger(){
    if(passenger<=capacity_low){
        npClear();                      // Limpa a matriz
        for(int i = 0; i<=24; i++){     // laço de repetição para acender todos os leds
            npSetLED(i, 0, 100, 0);     // seta do led 0 ao 24 
        }
        npWrite();                      // "escreve" os valores na matriz
    }
    else if(passenger<=capacity_median){;
        npClear();
        for(int i = 0; i<=24; i++){
            npSetLED(i, 100, 100, 0);
        }
        npWrite();
    }
    else if(passenger>capacity_max){
        npClear();
        for(int i = 0; i<=24; i++){
            npSetLED(i, 100, 0, 0);
        }
        npWrite();
    }
}

void draw_display(){
    ssd1306_clear(&tela);
    char buffer[20]; // Buffer para armazenar a string formatada
    sprintf(buffer, "Passageiros: %d", passenger); // Formata a string corretamente
    ssd1306_draw_string(&tela, 8, 20, 1, buffer);
    char text[20];
    sprintf(text, "Autonomia: %dKm", autonomy);
    ssd1306_draw_string(&tela, 8, 40, 1, text);
    ssd1306_show(&tela);
}

void simulation_battery(){
    if (time_us_64() - timer >= 3000000) { // verifica se passaram-se 3 segundos
            timer = time_us_64();   // Atualiza o tempo para o próximo estado
            autonomy--;             // decrementa um da bateria simulando simulando uma descarga progressiva
            draw_display();         //desenha o display para garantir que a autonomia esteja atualizada no mesmo
            if(autonomy==0){        //caso a autonomia chegue ao fim ele reseta as duas variaveis iniciando o ciclo novamente
                autonomy = 300;
                passenger = 0;
            }
                else if(autonomy<=60){
                set_led_rgb(1,0,0);     //luz vermelha se ela estiver abaixo de 20%
                }
                else if(autonomy<=150){
                    set_led_rgb(1,1,0); // luz amarela caso esteja abaixo de 50%
                }
                else if(autonomy<=300){
                    set_led_rgb(0,1,0); // luz verde                                 
                }   
    }
    if (to_ms_since_boot(get_absolute_time()) - time_transmission >= 10000) { 
        time_transmission = to_ms_since_boot(get_absolute_time());
        dns_gethostbyname(THINGSPEAK_SERVER, &server_ip, dns_callback, NULL); // envia informações a cada 10 segundos
    }
}
