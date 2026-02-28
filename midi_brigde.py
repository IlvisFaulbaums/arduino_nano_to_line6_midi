import serial
import mido
import time

SERIAL_PORT = '/dev/cu.usbserial-A5069RR4' 
BAUD_RATE = 115200

def run_bridge():
    try:
        outputs = mido.get_output_names()
        iac_port = next((s for s in outputs if 'IAC' in s or 'Bus' in s), None)
        
        if not iac_port:
            print("Kļūda: IAC Driver nav atrasts!")
            return

        outport = mido.open_output(iac_port)
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=0.1)
        
        print("Iztīru buferi no teksta...")
        time.sleep(2) # Pagaida, kamēr Arduino izrunājas
        ser.reset_input_buffer() 
        
        print(f"Savienots! Arduino -> {iac_port}")

        while True:
            if ser.in_waiting >= 3:
                # Nolasa vienu baitu, lai pārbaudītu, vai tas ir MIDI statuss (>127)
                first_byte = ser.read(1)
                if ord(first_byte) >= 0x80: 
                    # Ja tas ir MIDI statuss, nolasa atlikušos 2 baitus
                    other_bytes = ser.read(2)
                    raw = first_byte + other_bytes
                    try:
                        msg = mido.Message.from_bytes(raw)
                        outport.send(msg)
                        print(f"MIDI: {msg}")
                    except Exception:
                        pass # Ignorē kļūdainus ziņojumus
                else:
                    # Ja tas ir teksts (piem. 'I'), vienkārši ignorējam to
                    continue

    except KeyboardInterrupt:
        print("\nApturēts.")
    except Exception as e:
        print(f"Kļūda: {e}")

if __name__ == "__main__":
    run_bridge()