	component prueba_1 is
		port (
			clk_clk                          : in  std_logic := 'X'; -- clk
			i2c_0_i2c_serial_sda_in          : in  std_logic := 'X'; -- sda_in
			i2c_0_i2c_serial_scl_in          : in  std_logic := 'X'; -- scl_in
			i2c_0_i2c_serial_sda_oe          : out std_logic;        -- sda_oe
			i2c_0_i2c_serial_scl_oe          : out std_logic;        -- scl_oe
			i2c_1_i2c_serial_sda_in          : in  std_logic := 'X'; -- sda_in
			i2c_1_i2c_serial_scl_in          : in  std_logic := 'X'; -- scl_in
			i2c_1_i2c_serial_sda_oe          : out std_logic;        -- sda_oe
			i2c_1_i2c_serial_scl_oe          : out std_logic;        -- scl_oe
			i2c_2_i2c_serial_sda_in          : in  std_logic := 'X'; -- sda_in
			i2c_2_i2c_serial_scl_in          : in  std_logic := 'X'; -- scl_in
			i2c_2_i2c_serial_sda_oe          : out std_logic;        -- sda_oe
			i2c_2_i2c_serial_scl_oe          : out std_logic;        -- scl_oe
			i2c_pantalla_i2c_serial_sda_in   : in  std_logic := 'X'; -- sda_in
			i2c_pantalla_i2c_serial_scl_in   : in  std_logic := 'X'; -- scl_in
			i2c_pantalla_i2c_serial_sda_oe   : out std_logic;        -- sda_oe
			i2c_pantalla_i2c_serial_scl_oe   : out std_logic;        -- scl_oe
			pio_0_external_connection_export : out std_logic;        -- export
			pio_1_external_connection_export : out std_logic;        -- export
			spi_0_external_MISO              : in  std_logic := 'X'; -- MISO
			spi_0_external_MOSI              : out std_logic;        -- MOSI
			spi_0_external_SCLK              : out std_logic;        -- SCLK
			spi_0_external_SS_n              : out std_logic;        -- SS_n
			spi_sd_external_MISO             : in  std_logic := 'X'; -- MISO
			spi_sd_external_MOSI             : out std_logic;        -- MOSI
			spi_sd_external_SCLK             : out std_logic;        -- SCLK
			spi_sd_external_SS_n             : out std_logic         -- SS_n
		);
	end component prueba_1;

	u0 : component prueba_1
		port map (
			clk_clk                          => CONNECTED_TO_clk_clk,                          --                       clk.clk
			i2c_0_i2c_serial_sda_in          => CONNECTED_TO_i2c_0_i2c_serial_sda_in,          --          i2c_0_i2c_serial.sda_in
			i2c_0_i2c_serial_scl_in          => CONNECTED_TO_i2c_0_i2c_serial_scl_in,          --                          .scl_in
			i2c_0_i2c_serial_sda_oe          => CONNECTED_TO_i2c_0_i2c_serial_sda_oe,          --                          .sda_oe
			i2c_0_i2c_serial_scl_oe          => CONNECTED_TO_i2c_0_i2c_serial_scl_oe,          --                          .scl_oe
			i2c_1_i2c_serial_sda_in          => CONNECTED_TO_i2c_1_i2c_serial_sda_in,          --          i2c_1_i2c_serial.sda_in
			i2c_1_i2c_serial_scl_in          => CONNECTED_TO_i2c_1_i2c_serial_scl_in,          --                          .scl_in
			i2c_1_i2c_serial_sda_oe          => CONNECTED_TO_i2c_1_i2c_serial_sda_oe,          --                          .sda_oe
			i2c_1_i2c_serial_scl_oe          => CONNECTED_TO_i2c_1_i2c_serial_scl_oe,          --                          .scl_oe
			i2c_2_i2c_serial_sda_in          => CONNECTED_TO_i2c_2_i2c_serial_sda_in,          --          i2c_2_i2c_serial.sda_in
			i2c_2_i2c_serial_scl_in          => CONNECTED_TO_i2c_2_i2c_serial_scl_in,          --                          .scl_in
			i2c_2_i2c_serial_sda_oe          => CONNECTED_TO_i2c_2_i2c_serial_sda_oe,          --                          .sda_oe
			i2c_2_i2c_serial_scl_oe          => CONNECTED_TO_i2c_2_i2c_serial_scl_oe,          --                          .scl_oe
			i2c_pantalla_i2c_serial_sda_in   => CONNECTED_TO_i2c_pantalla_i2c_serial_sda_in,   --   i2c_pantalla_i2c_serial.sda_in
			i2c_pantalla_i2c_serial_scl_in   => CONNECTED_TO_i2c_pantalla_i2c_serial_scl_in,   --                          .scl_in
			i2c_pantalla_i2c_serial_sda_oe   => CONNECTED_TO_i2c_pantalla_i2c_serial_sda_oe,   --                          .sda_oe
			i2c_pantalla_i2c_serial_scl_oe   => CONNECTED_TO_i2c_pantalla_i2c_serial_scl_oe,   --                          .scl_oe
			pio_0_external_connection_export => CONNECTED_TO_pio_0_external_connection_export, -- pio_0_external_connection.export
			pio_1_external_connection_export => CONNECTED_TO_pio_1_external_connection_export, -- pio_1_external_connection.export
			spi_0_external_MISO              => CONNECTED_TO_spi_0_external_MISO,              --            spi_0_external.MISO
			spi_0_external_MOSI              => CONNECTED_TO_spi_0_external_MOSI,              --                          .MOSI
			spi_0_external_SCLK              => CONNECTED_TO_spi_0_external_SCLK,              --                          .SCLK
			spi_0_external_SS_n              => CONNECTED_TO_spi_0_external_SS_n,              --                          .SS_n
			spi_sd_external_MISO             => CONNECTED_TO_spi_sd_external_MISO,             --           spi_sd_external.MISO
			spi_sd_external_MOSI             => CONNECTED_TO_spi_sd_external_MOSI,             --                          .MOSI
			spi_sd_external_SCLK             => CONNECTED_TO_spi_sd_external_SCLK,             --                          .SCLK
			spi_sd_external_SS_n             => CONNECTED_TO_spi_sd_external_SS_n              --                          .SS_n
		);

