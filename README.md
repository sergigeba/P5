# PAV - P5: síntesis musical polifónica

## Entrega y reproducción

La práctica se entrega mediante un *pull request*. Desde un entorno Linux con Meson, Ninja y libsndfile instalados, la compilación se inicia con:

```sh
make release
```

Para compilar y generar todos los WAV de esta memoria en una sola operación, ejecutar desde la raíz:

```sh
make examples
```

El objetivo compila e instala `synth` y genera los WAV ADSR, trémolo, vibrato, clarinete FM, campana FM y Toy Story en sus carpetas `work/`. Los scores de esta memoria usan 120 ticks por negra y 120 negras por minuto, salvo que se indique lo contrario.

La forma general del sintetizador es `synth [opciones] <instrumentos> <score> <salida.wav>`. Para cargar efectos se añade `-e <fichero_de_efectos>`. El objetivo `make examples` aplica esta forma a todos los ejemplos y deja Toy Story con ganancia `TOYSTORY_GAIN=0.23`.

La ayuda de `synth --help` documenta las opciones de línea de comandos y las claves admitidas en las configuraciones de instrumentos y efectos. Esto permite consultar parámetros como la tabla de `Seno`, los ratios e índices FM, ADSR y frecuencia/profundidad de los efectos al reproducir los ejemplos.

Para probar `synth` directamente después de compilar:

```sh
SYNTH="$HOME/PAV/bin/synth"
"$SYNTH" --help
"$SYNTH" --gain 0.23 work/music/toystory.orc samples/ToyStory_A_Friend_in_me.sco work/music/toystory.wav
```

## 1. Envolvente ADSR

La envolvente multiplica cada muestra del oscilador por un nivel entre 0 y 1. El ataque (A) sube desde cero; la caída (D) baja hasta el mantenimiento (S); al soltar la tecla, la liberación (R) lleva el nivel a cero. Las figuras muestran los cuatro casos pedidos:

![Casos genérico, percusivo con tecla larga y corta, y plano](work/figures/adsr.svg)

Parámetros reproducibles (segundos para A/D/R y amplitud lineal para S):

| Caso | A | D | S | R | Uso ilustrado |
| --- | ---: | ---: | ---: | ---: | --- |
| Genérico | 0.30 | 0.45 | 0.45 | 0.55 | Se distinguen las cuatro fases |
| Percusivo | 0.015 | 1.20 | 0.00 | 0.08 | Ataque rápido y caída larga; sostener la nota permite oír la extinción antes de soltar |
| Percusivo, liberación anticipada | 0.015 | 1.20 | 0.00 | 0.08 | Soltar pronto inicia R y acorta abruptamente el sonido |
| Plano | 0.12 | 0.08 | 0.75 | 0.12 | Sin sobrecarga; sustain estable y release rápido |

En `EnvelopeADSR`, A, D y R se convierten a muestras con la frecuencia de muestreo. El nivel S se limita a `[0,1]`. Las fases cortas se representan con al menos dos muestras para evitar divisiones por cero. En los dos ejemplos percusivos se usa el mismo timbre y solo cambia el instante del evento de soltar la nota.

Las partituras para oír esos cuatro casos (el percusivo se presenta con dos duraciones de pulsación) son los ficheros `work/adsr/*.sco`; `make examples` genera sus audios correspondientes.

## 2. Instrumento Seno y búsqueda en tabla

`Seno` construye una tabla de un período, con `N` muestras (por defecto 256). La fase avanza según la frecuencia MIDI y se envuelve al completar el período. Para cada muestra se toman las dos posiciones vecinas y se interpola linealmente; esto permite frecuencias que no son un múltiplo entero del tamaño de tabla y reduce el error de cuantización frente a usar solo el índice entero.

![Puntos de la tabla y onda seno interpolada](work/figures/tabla_seno.svg)

Código de `instrument_seno.cpp`:

```cpp
Seno::Seno(const string &parameters) : adsr(SamplingRate, parameters),
    phase(0.0F), increment(0.0F), amplitude(0.0F) {
  KeyValue kv(parameters);
  int size = 256;
  kv.to_int("N", size);
  if (size < 16) size = 16;
  if (size > 65536) size = 65536;
  table.resize(size);
  for (int i = 0; i < size; ++i)
    table[i] = sin(2.0 * M_PI * i / size);
}

void Seno::command(long cmd, long note, long velocity) {
  if (cmd == 9) {
    const float frequency = 440.0F * pow(2.0, (note - 69.0) / 12.0);
    increment = table.size() * frequency / SamplingRate;
    phase = 0.0F;
    amplitude = max(0.0F, min(1.0F, velocity / 127.0F));
    bActive = true;
    adsr.start();
  } else if (cmd == 8) {
    adsr.stop();
  } else if (cmd == 0) {
    adsr.end();
    bActive = false;
  }
}

const vector<float> & Seno::synthesize() {
  if (!adsr.active() || !bActive) {
    x.assign(x.size(), 0.0F);
    bActive = false;
    return x;
  }
  const float count = static_cast<float>(table.size());
  for (unsigned int i = 0; i < x.size(); ++i) {
    const unsigned int left = static_cast<unsigned int>(phase) % table.size();
    const unsigned int right = (left + 1) % table.size();
    const float fraction = phase - floor(phase);
    x[i] = amplitude * (table[left] + fraction * (table[right] - table[left]));
    phase += increment;
    while (phase >= count) phase -= count;
  }
  if (!adsr(x)) bActive = false;
  return x;
}
```

El registro `Seno` y su fuente se incorporan a Meson para que `make release` lo incluya.

## 3. Efectos: trémolo y vibrato

Se aplican a una senoide de 440 Hz. El trémolo multiplica la amplitud por una oscilación de baja frecuencia. `fm` es la frecuencia de esa oscilación; `A` controla cuánto varía el nivel. Con `A=0.8`, la implementación oscila aproximadamente entre 0.2 y 1. El vibrato retrasa/adelanta las muestras con una modulación sinusoidal: `fm` fija la rapidez del cambio de tono e `I` fija el desplazamiento máximo en semitonos. No altera intencionadamente la amplitud.

![Comparación visual de trémolo y vibrato](work/figures/efectos.svg)

Los ficheros de `work/effects/` separan partitura, instrumento y efecto. En ambas partituras el evento 12 activa el efecto 1 del canal 2, así se compara un efecto por vez sobre la misma nota de referencia. `make examples` genera ambos WAV.

## 4. Síntesis FM

El oscilador implementa `x(t)=sin(φc + β sin(φm))`, equivalente a la ecuación FM sinusoidal de Chowning. `N1` y `N2` son las razones de portadora y moduladora respecto a la frecuencia fundamental de la nota: `fc=N1·f0`, `fm=N2·f0`. En esta implementación `I` se expresa como excursión máxima de tono en semitonos; se convierte a desviación `d=fc·(2^(I/12)-1)` y al índice clásico `β=d/fm`. Así, `N1`/`N2` determinan la posición de las bandas laterales y `I` controla cuántas tienen amplitud apreciable. La envolvente ADSR controla la amplitud del sonido. Opcionalmente, `I2` fija el índice final en semitonos e `I_T` el tiempo de transición entre `I` e `I2`.

Para el vibrato FM se usa una moduladora lenta, en vez de una razón `N2` de audiofrecuencia: `N1=1`, `N2=0.01` e `I=0.7` semitonos producen una portadora de 440 Hz cuya afinación oscila a unos 4.4 Hz. La figura resume la relación entre parámetros y resultado; `make examples` genera `work/doremi/vibrato_fm.wav`.

![Parámetros y forma esquemática del vibrato FM](work/figures/fm_vibrato.svg)

![Esquema de señal FM y parámetros del timbre de clarinete](work/figures/fm.svg)

Los dos ejemplos toman las relaciones de frecuencia descritas por Chowning para clarinete (`c/m=900/600`, índice clásico aproximado 4 al inicio y 2 al final) y campana (`c/m≈1/1.4`, índice inicial aproximado 10). Para conservar esos índices con nuestra entrada en semitonos se despeja `I=12·log₂(1+β·N2/N1)`: resultan aproximadamente 22.5 a 14.7 semitonos para el clarinete, y 46.9 a 0 para la campana. El índice del clarinete baja durante el ataque; el de la campana decae a lo largo de los 8 s de cada nota. Los scores contienen escalas diatónicas.

`make examples` genera los tres WAV FM con sus ficheros `.orc` y `.sco` correspondientes.

Referencia: John M. Chowning, “The Synthesis of Complex Audio Spectra by Means of Frequency Modulation”, *Journal of the Audio Engineering Society*, vol. 21, n.º 7, 1973, especialmente las secciones de tonos de viento y percusión. [Artículo](https://web.eecs.umich.edu/~fessler/course/100/misc/chowning-73-tso.pdf).

## 5. Orquestación de “You've Got a Friend in Me”

Se usa el score MIDI convertido incluido en `samples/ToyStory_A_Friend_in_me.sco`. El canal 1 lleva la melodía y se asigna a una senoide tabulada; el canal 2 lleva el bajo y usa FM armónica. Los instrumentos se contrastan con ataques rápidos, niveles moderados y liberaciones cortas.

La carpeta `work/music` contiene la configuración de los dos canales. Se conserva el score de entrada en `samples/`. El sintetizador ahora también escribe la cola de release después del último evento, para no cortar las notas finales.

`make examples` genera `work/music/toystory.wav`. La ganancia se guarda como `TOYSTORY_GAIN=0.23` en el Makefile; puede ajustarse al regenerar con `make examples TOYSTORY_GAIN=0.2`.

## Comprobación final de audio

Después de generar los WAV, escuchar cada ejemplo con volumen moderado. Comprobar que hay salida en ambos canales de Toy Story, que la cola de las últimas notas termina sin corte, y que los efectos y FM se distinguen claramente. Si Toy Story satura, reducir la ganancia con `make examples TOYSTORY_GAIN=0.2` y regenerarlo.

## Capturas de WaveSurfer pendientes

Añadir aquí capturas de los WAV finales abiertos en WaveSurfer. En cada captura deben quedar visibles la escala temporal y el nombre del archivo:

- [ ] Envolvente genérica y comparación de las percusivas larga y corta.
- [ ] Trémolo y vibrato con el mismo nivel de zoom; usar espectrograma para el vibrato si está disponible.
- [ ] Espectrogramas breves de clarinete y campana FM.
- [ ] Fragmento de Toy Story donde se aprecien melodía y bajo.
