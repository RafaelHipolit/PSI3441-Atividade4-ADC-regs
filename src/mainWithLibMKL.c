#include <MKL25Z4.h>

// ============================================================================
// FUNÇÃO DE DELAY (Fornecida)
// ============================================================================
void delayMs2(int n) {
    volatile int i;
    volatile int j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < 7000; j++) {}
    }
}

// ============================================================================
// INICIALIZAÇÃO DO ADC
// ============================================================================
void ADC0_Init2(void) {
    // 1. Habilitar o clock para o módulo ADC0 e para o PORT E (onde está o PTE20)
    SIM->SCGC6 |= SIM_SCGC6_ADC0_MASK;
    SIM->SCGC5 |= SIM_SCGC5_PORTE_MASK;

    // 2. Configurar o pino PTE20 para a função analógica padrão (Alt 0)
    PORTE->PCR[20] &= ~PORT_PCR_MUX_MASK; 
    PORTE->PCR[20] |= PORT_PCR_MUX(0);

    // 3. Configurar o ADC0 (Registrador CFG1):
    // - Divisor de clock do ADC por 2 (ADIV = 01)
    // - Modo de resolução de 12 bits (MODE = 01)
    ADC0->CFG1 = ADC_CFG1_ADIV(1) | ADC_CFG1_MODE(1);

    // 4. Configurar o registrador de controle e status 2 (SC2):
    // - Trigger por software (zerando o registrador)
    ADC0->SC2 = 0;
}

// ============================================================================
// LEITURA DO ADC
// ============================================================================
uint32_t ADC0_Read2(uint8_t channel) {
    // Escrever o canal desejado no registrador SC1A[0] inicia a conversão
    ADC0->SC1[0] = ADC_SC1_ADCH(channel);

    // Aguardar a flag COCO (Conversion Complete) ir para 1
    while (!(ADC0->SC1[0] & ADC_SC1_COCO_MASK)) {
        // Aguardando (Pooling)
    }

    // Retorna o resultado lido do registrador R[0] (limpa automaticamente a flag COCO)
    return ADC0->R[0];
}

// ============================================================================
// INICIALIZAÇÃO DOS GPIOs (LEDs)
// ============================================================================
void GPIO_Init2(void) {
    // 1. Habilitar o clock dos PORT B (Verde) e PORT D (Azul)
    SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK | SIM_SCGC5_PORTD_MASK;

    // 2. Configurar os pinos PTB19 e PTD1 como GPIO (Mux Alt 1)
    PORTB->PCR[19] = PORT_PCR_MUX(1);
    PORTD->PCR[1]  = PORT_PCR_MUX(1);

    // 3. Configurar os pinos como SAÍDA (1 no PDDR)
    PTB->PDDR |= (1 << 19); // LED Verde
    PTD->PDDR |= (1 << 1);  // LED Azul

    // 4. Inicializar os LEDs APAGADOS (Escrever 1 no PSOR, pois a lógica é invertida)
    PTB->PSOR = (1 << 19); 
    PTD->PSOR = (1 << 1);  
}

// ============================================================================
// PROGRAMA PRINCIPAL
// ============================================================================
int main2(void) {
    // Inicialização dos periféricos
    GPIO_Init2();
    ADC0_Init2();

    uint32_t adc_value;

    while (1) {
        // Realiza a leitura do canal 0 (PTE20)
        adc_value = ADC0_Read2(0);

        // Lógica de controle dos LEDs (Resolução de 12 bits: 0 a 4095)
        
        // 1) Se o valor for próximo de 3.3V (~4095) -> Acende o Azul
        if (adc_value > 3800) {
            PTD->PCOR = (1 << 1);   // Acende o LED Azul (nível lógico 0)
            PTB->PSOR = (1 << 19);  // Apaga o LED Verde (nível lógico 1)
        }
        // 2) Se o valor for próximo de 0V (~0) -> Acende o Verde
        else if (adc_value < 300) {
            PTB->PCOR = (1 << 19);  // Acende o LED Verde (nível lógico 0)
            PTD->PSOR = (1 << 1);   // Apaga o LED Azul (nível lógico 1)
        }
        // Valores intermediários -> Apaga ambos os LEDs
        else {
            PTB->PSOR = (1 << 19);  // Apaga Verde
            PTD->PSOR = (1 << 1);   // Apaga Azul
        }

        // Delay utilizando a função fornecida para não saturar a leitura
        delayMs2(100);
    }

    return 0;
}