import numpy as np

# --- Konfiguracja parametrów sygnału i plików ---
NUM_SAMPLES = 256         # Liczba próbek w okresie (rozmiar tablicy)
DAC_BITS = 12             # Rozdzielczość rejestru (12 bitów -> 0..4095)
MAX_VAL = (1 << DAC_BITS) - 1

BASE_NAME = "sawtooth_lut"
ARRAY_NAME = "sawtooth_wave"
DEFINE_NAME = "SAWTOOTH_WAVE_SIZE"

# --- 1. Generowanie sygnału piłokształtnego ---
# Liniowy wzrost od 0 do MAX_VAL w N krokach (endpoint=False zapewnia płynne zapętlenie okresu)
samples = np.linspace(0, MAX_VAL, NUM_SAMPLES, endpoint=False)
samples = np.round(samples).astype(np.uint16)

# --- 2. Zapis surowych danych do pliku .txt ---
txt_filename = f"{BASE_NAME}.txt"
np.savetxt(txt_filename, samples, fmt="%d")

# --- 3. Generowanie pliku nagłówkowego .h ---
h_filename = f"{BASE_NAME}.h"
guard_name = f"{BASE_NAME.upper()}_H"

h_content = f"""#ifndef {guard_name}
#define {guard_name}

#include <stdint.h>

#define {DEFINE_NAME} {NUM_SAMPLES}

extern const uint16_t {ARRAY_NAME}[{DEFINE_NAME}];

#endif // {guard_name}
"""

with open(h_filename, "w", encoding="utf-8") as f:
    f.write(h_content)

# --- 4. Generowanie pliku źródłowego .c ---
c_filename = f"{BASE_NAME}.c"

# Formatowanie wartości z pliku .txt do postaci czytelnej tablicy w C (po 16 wartości w wierszu)
loaded_samples = np.loadtxt(txt_filename, dtype=np.uint16)
rows = []
for i in range(0, len(loaded_samples), 16):
    chunk = ", ".join(f"{val:4d}" for val in loaded_samples[i:i+16])
    rows.append(f"    {chunk}")
array_body = ",\n".join(rows)

c_content = f"""#include "{h_filename}"

const uint16_t {ARRAY_NAME}[{DEFINE_NAME}] = {{
{array_body}
}};
"""

with open(c_filename, "w", encoding="utf-8") as f:
    f.write(c_content)

print(f"Wygenerowano pliki: {h_filename}, {c_filename}, {txt_filename}")