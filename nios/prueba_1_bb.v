
module prueba_1 (
	clk_clk,
	i2c_0_i2c_serial_sda_in,
	i2c_0_i2c_serial_scl_in,
	i2c_0_i2c_serial_sda_oe,
	i2c_0_i2c_serial_scl_oe,
	i2c_1_i2c_serial_sda_in,
	i2c_1_i2c_serial_scl_in,
	i2c_1_i2c_serial_sda_oe,
	i2c_1_i2c_serial_scl_oe,
	i2c_2_i2c_serial_sda_in,
	i2c_2_i2c_serial_scl_in,
	i2c_2_i2c_serial_sda_oe,
	i2c_2_i2c_serial_scl_oe,
	i2c_pantalla_i2c_serial_sda_in,
	i2c_pantalla_i2c_serial_scl_in,
	i2c_pantalla_i2c_serial_sda_oe,
	i2c_pantalla_i2c_serial_scl_oe,
	pio_0_external_connection_export,
	pio_1_external_connection_export,
	spi_0_external_MISO,
	spi_0_external_MOSI,
	spi_0_external_SCLK,
	spi_0_external_SS_n,
	spi_sd_external_MISO,
	spi_sd_external_MOSI,
	spi_sd_external_SCLK,
	spi_sd_external_SS_n);	

	input		clk_clk;
	input		i2c_0_i2c_serial_sda_in;
	input		i2c_0_i2c_serial_scl_in;
	output		i2c_0_i2c_serial_sda_oe;
	output		i2c_0_i2c_serial_scl_oe;
	input		i2c_1_i2c_serial_sda_in;
	input		i2c_1_i2c_serial_scl_in;
	output		i2c_1_i2c_serial_sda_oe;
	output		i2c_1_i2c_serial_scl_oe;
	input		i2c_2_i2c_serial_sda_in;
	input		i2c_2_i2c_serial_scl_in;
	output		i2c_2_i2c_serial_sda_oe;
	output		i2c_2_i2c_serial_scl_oe;
	input		i2c_pantalla_i2c_serial_sda_in;
	input		i2c_pantalla_i2c_serial_scl_in;
	output		i2c_pantalla_i2c_serial_sda_oe;
	output		i2c_pantalla_i2c_serial_scl_oe;
	output		pio_0_external_connection_export;
	output		pio_1_external_connection_export;
	input		spi_0_external_MISO;
	output		spi_0_external_MOSI;
	output		spi_0_external_SCLK;
	output		spi_0_external_SS_n;
	input		spi_sd_external_MISO;
	output		spi_sd_external_MOSI;
	output		spi_sd_external_SCLK;
	output		spi_sd_external_SS_n;
endmodule
