-- cycle_timer.vhd
-- Tugas hardware: periferal timer (penghitung siklus 32 bit) untuk RV32 Game Kit
-- Kelompok 2 - Kelas D
--
-- Cara kerja:
--   * Setiap siklus clock (25 MHz), cnt bertambah 1.
--   * CPU MEMBACA alamat 0x2000_0020  -> mendapat nilai cnt (jumlah siklus).
--   * CPU MENULIS alamat 0x2000_0020  -> cnt di-reset ke 0 (data yang ditulis diabaikan).
--   * Pada 25 MHz, cnt penuh (overflow) setelah sekitar 171 detik.
--
-- Pemakaian di C:
--   #define TIMER (*(volatile uint32_t *)0x20000020u)
--   TIMER = 0;  ...kode yang diukur...  waktu_siklus = TIMER;

library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity cycle_timer is
    port (
        clk   : in  std_logic;                       -- clock inti (25 MHz)
        rst   : in  std_logic;                       -- reset aktif TINGGI ('1' = reset)
        we    : in  std_logic;                       -- '1' saat CPU menulis alamat timer
        count : out std_logic_vector(31 downto 0)    -- nilai penghitung untuk dibaca CPU
    );
end entity cycle_timer;

architecture rtl of cycle_timer is
    signal cnt : unsigned(31 downto 0) := (others => '0');
begin
    process (clk)
    begin
        if rising_edge(clk) then
            if rst = '1' or we = '1' then
                cnt <= (others => '0');
            else
                cnt <= cnt + 1;
            end if;
        end if;
    end process;

    count <= std_logic_vector(cnt);
end architecture rtl;
