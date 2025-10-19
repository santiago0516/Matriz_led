#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#define RESET  PC0
#define DATA   PC1
#define CLK    PC2
#define LATCH  PC3
#define PORTx  PORTC

#define DATA_ALTO   (PORTx |=  (1<<DATA))
#define DATA_BAJO   (PORTx &= ~(1<<DATA))
#define CLK_ALTO    (PORTx |=  (1<<CLK))
#define CLK_BAJO    (PORTx &= ~(1<<CLK))
#define LATCH_ALTO  (PORTx |=  (1<<LATCH))
#define LATCH_BAJO  (PORTx &= ~(1<<LATCH))
#define RESET_ALTO  (PORTx |=  (1<<RESET))
#define RESET_BAJO  (PORTx &= ~(1<<RESET))


uint8_t DIG_M[10][8] = {			   //Matriz de digitos (0...9)
	{62, 65, 73, 73, 73, 65, 62, 0},   // 0
	{8, 24, 40, 8, 8, 8, 62, 0},       // 1
	{62, 65, 1, 62, 64, 64, 127, 0},   // 2
	{62, 65, 1, 30, 1, 65, 62, 0},     // 3
	{66, 66, 66, 127, 2, 2, 2, 0},     // 4
	{127, 64, 64, 126, 1, 1, 126, 0},  // 5
	{62, 65, 64, 126, 65, 65, 62, 0},  // 6
	{127, 1, 2, 4, 8, 16, 16, 0},      // 7
	{62, 65, 65, 62, 65, 65, 62, 0},   // 8
	{62, 65, 65, 63, 1, 65, 62, 0}     // 9
};

uint8_t LET_M[11][8] = {						// Matriz de letras
	{124, 66, 66, 124, 64, 64, 64, 0},          // P
	{126, 64, 64, 126, 64, 64, 126, 0},         // E
	{124, 66, 66, 124, 72, 68, 66, 0},		    // R
	{124, 34, 34, 34, 34, 34, 124, 0},			// D
	{62, 65, 65, 65, 65, 65, 62, 0},            // O
	{130, 194, 162, 146, 138, 134, 130, 0},     // N
	{64, 64, 64, 64, 64, 64, 126, 0},           // L
	{24, 36, 66, 66, 126, 66, 66, 0},           // A
	{66, 102, 90, 90, 66, 66, 66, 0},           // M
	{126, 64, 64, 126, 64, 64, 64, 0},           // F
	{126, 24, 24, 24, 24, 24, 126, 0}			// I	
};

const uint8_t niveles[5][8] = {					//Matriz circulo
	{0b00000000, 0b00000000, 0b00000000, 0b00011000, 0b00011000, 0b00000000, 0b00000000, 0b00000000}, // Centro
	{0b00000000, 0b00000000, 0b00111100, 0b00111100, 0b00111100, 0b00000000, 0b00000000, 0b00000000}, // Anillo 1
	{0b00000000, 0b01111110, 0b01111110, 0b01111110, 0b01111110, 0b01111110, 0b00000000, 0b00000000}, // Anillo 2
	{0b00111100, 0b01111110, 0b11111111, 0b11111111, 0b11111111, 0b01111110, 0b00111100, 0b00000000}, // Anillo 3
	{0b01111110, 0b11111111, 0b11111111, 0b11111111, 0b11111111, 0b11111111, 0b01111110, 0b00000000}  // Completo
};

/*
	Configuracion de las distintas palabras utilizadas
*/

uint8_t p1[6]={0,1,2,3,4,5};		//perdon
uint8_t p2[3]={0,4,2};				//por
uint8_t p3[2]={6,7};				//la
uint8_t p4[6]={3,1,8,4,2,7};		//demora
uint8_t p5[5]={0,2,4,9,1};			//profe
uint8_t p6[3]={9,10,5};				//fin
uint8_t carita[8] = {0,0,20,20,65,34,28,0};//vector carita
	

void EnviarByte(uint8_t data) {				//Funcion encargada de enviar la data a los 74hc595
	for (uint8_t i = 0; i < 8; i++) {
		if (data & 0b00000001) DATA_ALTO; else DATA_BAJO;
		CLK_ALTO; _delay_us(1);
		CLK_BAJO; _delay_us(1);
		data >>= 1;
	}
}

void mostrar(uint8_t fila, uint8_t col) {
	LATCH_BAJO;
	EnviarByte(fila);						//Se envia el byte con las filas que deben activarse al segundo shift register
	EnviarByte(col);						//Se envia el byte con las columnas que deben activarse(activo bajo) al primer shift register
	LATCH_ALTO;
}
void contar(uint8_t valor){
	for(uint8_t j=0; j<20; j++){				   //Cantidad de veces que se refresca el valor
		for (uint8_t i = 0; i < 8; i++) {		   //
			uint8_t fila = (128>>i);			   // Para la fila es necesario enviar primero el msb
			uint8_t columnas = ~(DIG_M[valor][i]); // Se envia el inverso pues las columnas se activan en bajo
			mostrar(fila, columnas);			   //
			_delay_ms(1);						   //Tiempo de espera entre el barrido de cada fila
		}										   //
		_delay_ms(10);							   //Tiempo de espera entre cada refresco (n iteraciones*10ms =>tiempo que permanece el dato visiblemente en la matriz)
	}
}

void EnviarPalabra(uint8_t *palabras, uint8_t tamano) { //Se usa un puntero para utilizar el vector(palabra) como argumento
	uint8_t desplazado=0;								//
	for(uint8_t p = 0; p < tamano; p++){				//Recorre todas las letras del arreglo(que contiene la palabra) 
		uint8_t n=0;									//
		while(n<16){									// Desplazamiento de la letra
			uint8_t stop_now = 0;						// Se inicializa la bandera stop_now en cero cada vez que vuelve a iniciar el ciclo
			for(uint8_t j = 0; j < 10; j++){			// Refresco
				if (stop_now) break;					// Si n==8, se actualiza la banera y se sale del for() de refresco y se aumenta n++
				for(uint8_t i = 0; i < 8; i++){ 
					uint8_t fila = 128 >> i;
					uint8_t columnas_actuales = LET_M[palabras[p]][i];
					uint8_t columnas_siguientes = (p + 1 < tamano) ? LET_M[palabras[p + 1]][i] : 0;  // Se usa como prevención, pues p+1 puede ser mayor al numero de elementos de la matriz. En caos tal, solo se establece en cero
					
					if(p==0){
						if(n<8){
							desplazado=(columnas_actuales)>>(8-n);									   //Se desplaza columnas_actuales de tal forma que los bits de mayor peso sean los bits de menor pese de desplazado.  
						}else if(n>=8){
							desplazado = (columnas_actuales << (n-8))|(columnas_siguientes>>(16-n));   // Mientras la letra actual "sale" (columnas actuales), "entra" la letra siguiente (columnas_siguientes)
						}
					}else{
						if(n==8){n=16; stop_now = 1; break;}										   // Al octavo desplazamiento, la letra actual(columnas_actuales) está completamente "fuera" de la matriz,
						desplazado=((columnas_actuales)<<n)|((columnas_siguientes)>>(8-n));			   // es decir, es necesario actulizar la letra actual de tal forma que pase a ser la letra siguiente.
						}																			   // Entonces se establece n=16 cuando n==8 (la octava iteracion) para salir del while y se aumente en uno p (p++)		
					mostrar(fila, ~desplazado);
					_delay_ms(1);
				}
				_delay_ms(10);
			}
		   n++;
		}
	}
}


void MostrarCarita() {
	for(uint8_t rep=0; rep<100; rep++){           // refresco
		for(uint8_t i=0; i<8; i++){               // recorrer cada fila
			uint8_t fila = 128 >> i;              // selecciona la fila activa
			uint8_t columnas = ~(carita[i]);	  // columnas (activo bajo)
			mostrar(fila, columnas);
			_delay_ms(1);
		}
		_delay_ms(10);
	}
}

void circulo() {
	for (int paso = 4; paso >= 0; paso--) {
		for (uint8_t rep = 0; rep < 10; rep++) {		 //Refresco
			for (uint8_t fila = 0; fila < 8; fila++) {	 //El circulo comienza "lleno" , para, posteriormente, irse apagando gradualmente de afuera hacia el centro
				uint8_t f = 128 >> fila;
				uint8_t columnas = ~(niveles[paso][fila]);
				mostrar(f, columnas);
				_delay_ms(1);
			}
		}
		_delay_ms(5);
	}
	for (int paso = 0; paso <= 4; paso++) {				////El circulo comienza "vacio" , para, posteriormente, irse encendiendo gradualmente de adentro hacia el afuera
		for (uint8_t rep = 0; rep < 10; rep++) {
			for (uint8_t fila = 0; fila < 8; fila++) {
				uint8_t f = 128 >> fila;
				uint8_t columnas = ~(niveles[paso][fila]);
				mostrar(f, columnas);
				_delay_ms(1);
			}
		}
		_delay_ms(5);
	}
}

int main(void) {
	DDRC = 0xFF;
	RESET_ALTO; 
	CLK_BAJO; LATCH_BAJO; DATA_BAJO;

	while (1) {							
		for(uint8_t i=0; i<10; i++){contar(i);}				// Cuenta
		for(uint8_t i=10; i>=1; i--){contar(i-1);}			// Descuenta 
		EnviarPalabra(p1,6);								// Animacion 1: Envio de palabras (Frase)
		EnviarPalabra(p2,3);
		EnviarPalabra(p3,2);
		EnviarPalabra(p4,6);
		EnviarPalabra(p5,5);
		MostrarCarita();									// Decoracion: carita feliz
		for(uint8_t j=0; j<5;j++){circulo();}				// Animacion 2: Circulo
		_delay_ms(500);
		EnviarPalabra(p6,3);								//Se envia la palabra: fin.
		_delay_ms(500);
	}
}
