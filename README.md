# CPE-2600 Lab 12: Multithreading

Logan Smouter

Section: CPE-2600 131

## Lab 11: Multiprocessing

### Implementation

`mandel` renders one Mandelbrot image. `mandelmovie` uses `fork` and `exec` to run independent `mandel` children, forking to the requested number of forks. By default it renders 50 frames centered at `(-0.38, -0.665)`, reducing the scale by 10% for each frame. It waits for all children and reports a failure if a frame could not be generated.

Build both programs with:

```bash
make
```

Generate the default 50 frames with, for example, four child processes:

```bash
./mandelmovie -p 4
```

The frames are named `mandel0.jpg` through `mandel49.jpg`. Use `./mandelmovie -h` for all options. For example, `-n` changes the number of frames, `-x` and `-y` set the zoom center, `-s` sets the first frame's scale, and `-z` sets the scale multiplier per frame.

Create the movie from the frame sequence with:

```bash
ffmpeg -i 'mandel%d.jpg' mandel.mpg
```

## Runtime report

The graph show elapsed (real) time for each process count.

![Runtime by child process count](runtime-results.png)

**Discussion:** Run time decreased from 17.91 seconds with one child to 2.84 seconds with 20 children (about 6.3 times faster). With 50 children, run time increased to 3.368 seconds, so more processes did not always improve performance. Process scheduling, resource usage, and other OS activity can affect the results.

## Lab 12: Multithreading

### Implementation

The `mandelmovie` program accepts a `-t` option and passes the requested thread count to each `mandel` child. The default is one thread per image, and supported counts range from 1 through 20. For each image, `mandel` divides the rows into separate regions, passes each region's parameters to a pthread, and joins all workers before saving the image. Processes continue to render separate frames.

### Runtime results

Each entry is the time it took in seconds to generate 50 images. Rows show the maximum number of concurrent child processes and columns show the number of threads per image.

| Processes | 1 thread | 2 threads | 5 threads | 10 threads | 20 threads |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 14.37 | 8.60 | 5.01 | 3.40 | 3.46 |
| 2 | 7.35 | 5.21 | 3.08 | 2.88 | 2.81 |
| 5 | 3.78 | 2.51 | 2.30 | 2.23 | 2.28 |
| 10 | 2.23 | 2.27 | 2.21 | 2.25 | 2.19 |
| 20 | 2.25 | 2.30 | 2.20 | 2.24 | 2.26 |
| 50 | 2.25 | 2.20 | 2.16 | 2.18 | 2.23 |

### Discussion

Both multiprocessing and multithreading reduced runtime from the one-process, one-thread baseline of 14.37 seconds. With one thread per image, increasing from 1 to 20 processes reduced runtime to 2.25 seconds. With one process, increasing from 1 to 20 threads reduced runtime to 3.46 seconds. In these measurements, multiprocessing had the larger effect when each technique was varied separately. Different frames can run independently across processors, while threads divide a single frame into fixed regions that may take different amounts of time to compute.

The lowest measured runtime was 2.16 seconds with 50 processes and 5 threads per image. Several combinations were close to that time, including 10 processes with 20 threads at 2.19 seconds. The results started to stagnate around 2.2 seconds, where I assume available processing capacity, scheduling, and thread-management limited further improvements. 