library ieee;
use ieee.std_logic_1164.all;

entity top_i2c_2 is
    port (
        i2c_sda_in   : out std_logic;
        i2c_scl_in   : out std_logic;
        i2c_sda_oute : in  std_logic;
        i2c_scl_oute : in  std_logic; -- CORREGIDO: Debe ser 'in' para controlar el bus
        ADXL_CS      : out std_logic;
        ADXL_SDO     : out std_logic;
        SDA          : inout std_logic;
        SCL          : inout std_logic
    );
end top_i2c_2; -- CORREGIDO: Faltaba cerrar la entidad

architecture comp of top_i2c_2 is -- CORREGIDO: Faltaba la palabra 'is'
begin 

    -- ESCRITURA DEL BUS (Open Drain Logic)
    -- Si el enable es '1', tiramos la línea a tierra ('0'). 
    -- Si no, la dejamos flotando ('Z') para que la resistencia de pull-up la suba a '1'.
    
    -- CORREGIDO: El punto y coma va AL FINAL de la instrucción completa, no después del '1'.
    SDA <= '0' when i2c_sda_oute = '1' else 'Z';
    
    SCL <= '0' when i2c_scl_oute = '1' else 'Z';
    
    -- Lectura del bus de datos
    i2c_sda_in <= SDA;
    i2c_scl_in <= SCL;
	 -- 1. Obligar al ADXL345 a entrar en modo I2C (CS = '1')
ADXL_CS <= '1';

-- 2. Elegir la dirección I2C (SDO = '0' para que su dirección sea 0x53)
ADXL_SDO <= '0';

end architecture; -- CORREGIDO: Se eliminó "end begin" que no existe