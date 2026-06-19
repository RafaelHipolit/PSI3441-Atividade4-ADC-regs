// ============================================================================
// DEFINIÇÃO MANUAL DE REGISTRADORES
// ============================================================================

// --- System Clock Gating Control (SIM) ---
#define SIM_SCGC5   (*((volatile unsigned int*)0x40048038))
#define SIM_SCGC6   (*((volatile unsigned int*)0x4004803C))

// --- Pin Control Register (PORT) ---
#define PORTB_PCR19 (*((volatile unsigned int*)0x4004A04C))
#define PORTD_PCR1  (*((volatile unsigned int*)0x4004C004))
#define PORTE_PCR20 (*((volatile unsigned int*)0x4004D050)) // Adicionado para PTE20 (ADC)

// --- General Purpose Input/Output (GPIO) ---
#define GPIOB_PDDR (*((volatile unsigned int*)0x400FF054))
#define GPIOD_PDDR (*((volatile unsigned int*)0x400FF0D4))

#define GPIOB_PSOR (*((volatile unsigned int*)0x400FF044))
#define GPIOD_PSOR (*((volatile unsigned int*)0x400FF0C4))

#define GPIOB_PCOR (*((volatile unsigned int*)0x400FF048))
#define GPIOD_PCOR (*((volatile unsigned int*)0x400FF0C8)) // Adicionado (Clear Azul)

// --- Analog-to-Digital Converter (ADC0) ---
#define ADC0_SC1A  (*((volatile unsigned int*)0x4003B000)) 
#define ADC0_CFG1  (*((volatile unsigned int*)0x4003B008))
#define ADC0_SC2   (*((volatile unsigned int*)0x4003B020)) // Adicionado (Status/Control 2)
#define ADC0_RA    (*((volatile unsigned int*)0x4003B010)) // Adicionado (Data Result)

// ============================================================================
// DEFINIÇÃO MANUAL DE MÁSCARAS
// ============================================================================

#define BIT(x) (1 << (x))

// Máscaras de Clock (SCGC5 e SCGC6)
#define CLOCK_PORTB BIT(10)
#define CLOCK_PORTD BIT(12)
#define CLOCK_PORTE BIT(13)
#define CLOCK_ADC0  BIT(27)

// Máscaras de Mux (PCR)
#define MUX_ANALOG  (0)       // Alternativa 0 = Analógico nativo
#define MUX_GPIO    BIT(8)    // Alternativa 1 = GPIO (1 << 8)

// Máscaras de Configuração do ADC
#define ADC_CFG1_12BIT  BIT(2) // Resolução de 12 bits (Modo = 01)
#define ADC_CFG1_DIV2   BIT(5) // Divisor de clock do ADC = 2 (ADIV = 01)
#define ADC_SC1A_COCO   BIT(7) // Flag de Conversão Completa

// ============================================================================
// FUNÇÕES AUXILIARES
// ============================================================================

void delayMs(int n) {
    volatile int i;
    volatile int j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < 7000; j++) {}
    }
}

void ADC0_Init(void) {
    // 1. Habilitar os Clocks para ADC0 e PORTE
    SIM_SCGC6 |= CLOCK_ADC0;
    SIM_SCGC5 |= CLOCK_PORTE;

    // 2. Configurar PTE20 como entrada analógica (Zerar MUX)
    PORTE_PCR20 = MUX_ANALOG;

    // 3. Configurar ADC0 (Clock div/2, Resolução 12 bits)
    ADC0_CFG1 = ADC_CFG1_DIV2 | ADC_CFG1_12BIT;

    // 4. Configurar SC2 para trigger via Software
    ADC0_SC2 = 0;
}

unsigned int ADC0_Read(unsigned char channel) {
    // Escreve o canal no SC1A e zera a flag de interrupção
    ADC0_SC1A = channel;

    // Aguarda a flag COCO (Conversion Complete) ficar igual a 1
    while (!(ADC0_SC1A & ADC_SC1A_COCO)) {
        // Pooling - aguardando o fim da conversão
    }

    // Retornar o valor lido do registrador de resultados
    return ADC0_RA;
}

void GPIO_Init(void) {
    // 1. Habilitar o clock dos PORT B e PORT D
    SIM_SCGC5 |= CLOCK_PORTB | CLOCK_PORTD;

    // 2. Configurar os pinos PTB19 e PTD1 como GPIO (Alt 1)
    PORTB_PCR19 = MUX_GPIO;
    PORTD_PCR1  = MUX_GPIO;

    // 3. Configurar como SAÍDA (PDDR)
    GPIOB_PDDR |= BIT(19);
    GPIOD_PDDR |= BIT(1);

    // 4. Inicializar APAGADOS (PSOR = 1, lógica invertida)
    GPIOB_PSOR = BIT(19);
    GPIOD_PSOR = BIT(1);
}

// ============================================================================
// PROGRAMA PRINCIPAL
// ============================================================================

int main(void) {
    GPIO_Init();
    ADC0_Init();

    unsigned int adc_value;

    while (1) {
        // O pino PTE20 está ligado ao canal 0 do ADC
        adc_value = ADC0_Read(0);

        // Lógica de LEDs: Resolução de 12 bits (0 a 4095)
        
        // 1) Próximo de 3.3V (~4095) -> Acende Azul
        if (adc_value > 3800) {
            GPIOD_PCOR = BIT(1);   // Acende Azul (Limpa bit)
            GPIOB_PSOR = BIT(19);  // Apaga Verde (Seta bit)
        }
        // 2) Próximo de 0V (~0) -> Acende Verde
        else if (adc_value < 300) {
            GPIOB_PCOR = BIT(19);  // Acende Verde (Limpa bit)
            GPIOD_PSOR = BIT(1);   // Apaga Azul (Seta bit)
        }
        // Valores intermediários -> Apaga ambos
        else {
            GPIOB_PSOR = BIT(19);  // Apaga Verde
            GPIOD_PSOR = BIT(1);   // Apaga Azul
        }

        delayMs(100);
    }

    return 0;
}