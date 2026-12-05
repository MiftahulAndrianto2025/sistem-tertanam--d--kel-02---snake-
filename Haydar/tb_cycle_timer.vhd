-- tb_cycle_timer.vhd
-- Testbench untuk cycle_timer (Kelompok 2 - Kelas D)
-- Menguji: (1) reset -> 0, (2) menghitung naik tiap siklus,
--          (3) tulis ('we') mereset ke 0, (4) lanjut menghitung setelah reset.
-- Hasil: tertulis "TESTBENCH LULUS" di konsol bila semua assert benar.

library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity tb_cycle_timer is
end entity tb_cycle_timer;

architecture sim of tb_cycle_timer is
    signal clk   : std_logic := '0';
    signal rst   : std_logic := '1';
    signal we    : std_logic := '0';
    signal count : std_logic_vector(31 downto 0);
    signal done  : std_logic := '0';
begin
    dut : entity work.cycle_timer
        port map (clk => clk, rst => rst, we => we, count => count);

    -- clock 25 MHz (periode 40 ns)
    clk_gen : process
    begin
        while done = '0' loop
            clk <= '0'; wait for 20 ns;
            clk <= '1'; wait for 20 ns;
        end loop;
        wait;
    end process;

    stim : process
    begin
        -- 1) reset
        rst <= '1'; we <= '0';
        wait until rising_edge(clk);
        wait until rising_edge(clk);
        rst <= '0';
        wait for 1 ns;
        assert unsigned(count) = 0
            report "GAGAL: count harus 0 setelah reset" severity failure;

        -- 2) hitung 10 siklus
        for i in 1 to 10 loop
            wait until rising_edge(clk);
        end loop;
        wait for 1 ns;
        assert unsigned(count) = 10
            report "GAGAL: count harus 10 setelah 10 siklus" severity failure;

        -- 3) tulis dari CPU (we) -> reset ke 0
        we <= '1';
        wait until rising_edge(clk);
        wait for 1 ns;
        we <= '0';
        assert unsigned(count) = 0
            report "GAGAL: count harus 0 setelah penulisan (we)" severity failure;

        -- 4) lanjut menghitung 5 siklus
        for i in 1 to 5 loop
            wait until rising_edge(clk);
        end loop;
        wait for 1 ns;
        assert unsigned(count) = 5
            report "GAGAL: count harus 5 setelah 5 siklus" severity failure;

        report "TESTBENCH LULUS" severity note;
        done <= '1';
        wait;
    end process;
end architecture sim;
