# Set the input file name
datafile = "data.csv"

# Set the output file name
outputfile = "plot.png"

# Set the title and labels for the plot
set title "Angle vs. Time"
set xlabel "Time"
set ylabel "Angle"

# Set the legend
set key top left

# Plot the data
plot datafile using 1:2 with lines title "Angle 1", \
     datafile using 1:3 with lines title "Angle 2"

# Save the plot to a file
set terminal pngcairo
set output outputfile
replot
