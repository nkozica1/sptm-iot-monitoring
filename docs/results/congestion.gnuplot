set terminal pngcairo size 1400,900 enhanced font "Arial,13"
set output "iot-results/slika3.png"
set datafile separator comma

set multiplot layout 2,2
set grid
set key off
set xlabel "Dodatno opterecenje [Mbps]"
set xrange [-0.3:8.3]
set xtics (0,4,6,8)
set style line 1 lc rgb "#205493" lw 2 pt 7 ps 1.2

set ylabel "PDR [%]"
set yrange [0:105]
plot "iot-results/congestion-summary.csv" \
every ::1 using 1:8:9 with yerrorlines ls 1

set ylabel "Kasnjenje [ms]"
set yrange [0:300]
plot "iot-results/congestion-summary.csv" \
every ::1 using 1:10:11 with yerrorlines ls 1

set ylabel "Energija po senzoru [J]"
set yrange [0:60]
plot "iot-results/congestion-summary.csv" \
every ::1 using 1:12:13 with yerrorlines ls 1

set ylabel "Ostvareni throughput [Mbps]"
set yrange [0:5]
plot "iot-results/congestion-summary.csv" \
every ::1 using 1:14:15 with yerrorlines ls 1

unset multiplot
set output
