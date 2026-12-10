/** 
* mandel.c
* Based on example code found here:
* https://users.cs.fiu.edu/~cpoellab/teaching/cop4610_fall22/project3.html
*
* Converted to use jpg instead of BMP and other minor changes
*  
**/
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "jpegrw.h"

#define MAX_THREADS 20

// Each worker gets its own row range and uses the full image's coordinates.
struct image_region {
	imgRawImage *image;
	double xmin, xmax, ymin, ymax;
	int max_iterations;
	unsigned int first_row, end_row;
};

// local routines
static int iteration_to_color( int i, int max );
static int iterations_at_point( double x, double y, int max );
static int compute_image(imgRawImage *img, double xmin, double xmax,
			 double ymin, double ymax, int max, int thread_count);
static void show_help();


int main( int argc, char *argv[] )
{
	int c;

	// These are the default configuration values used
	// if no command line arguments are given.
	const char *outfile = "mandel.jpg";
	double xcenter = 0;
	double ycenter = 0;
	double xscale = 4;
	double yscale = 0; // calc later
	int    image_width = 1000;
	int    image_height = 1000;
	int    max = 1000;
	int    thread_count = 1;

	// For each command line argument given,
	// override the appropriate configuration value.

	while((c = getopt(argc,argv,"x:y:s:W:H:m:t:o:h"))!=-1) {
		switch(c) 
		{
			case 'x':
				xcenter = atof(optarg);
				break;
			case 'y':
				ycenter = atof(optarg);
				break;
			case 's':
				xscale = atof(optarg);
				break;
			case 'W':
				image_width = atoi(optarg);
				break;
			case 'H':
				image_height = atoi(optarg);
				break;
			case 'm':
				max = atoi(optarg);
				break;
			case 't': {
				char *end;
				long count = strtol(optarg, &end, 10);
				if (end == optarg || *end != '\0' || count < 1 || count > MAX_THREADS) {
					fprintf(stderr, "-t must be between 1 and %d\n", MAX_THREADS);
					return EXIT_FAILURE;
				}
				thread_count = (int)count;
				break;
			}
			case 'o':
				outfile = optarg;
				break;
			case 'h':
				show_help();
				exit(0);
				break;
			case '?':
				return EXIT_FAILURE;
		}
	}

	// Calculate y scale based on x scale (settable) and image sizes in X and Y (settable)
	yscale = xscale / image_width * image_height;

	// Display the configuration of the image.
	printf("mandel: x=%lf y=%lf xscale=%lf yscale=%1f max=%d outfile=%s\n",xcenter,ycenter,xscale,yscale,max,outfile);

	// Create a raw image of the appropriate size.
	imgRawImage* img = initRawImage(image_width,image_height);

	// Fill it with a black
	setImageCOLOR(img,0);

	// Compute the Mandelbrot image
	if (compute_image(img, xcenter-xscale/2, xcenter+xscale/2,
			  ycenter-yscale/2, ycenter+yscale/2, max, thread_count) != 0) {
		freeRawImage(img);
		return EXIT_FAILURE;
	}

	// Save the image in the stated file.
	storeJpegImageFile(img,outfile);

	// free the mallocs
	freeRawImage(img);

	return 0;
}




// Return the number of iterations at point x, y
// in the Mandelbrot space, up to a maximum of max.

int iterations_at_point( double x, double y, int max )
{
	double x0 = x;
	double y0 = y;

	int iter = 0;

	while( (x*x + y*y <= 4) && iter < max ) {

		double xt = x*x - y*y + x0;
		double yt = 2*x*y + y0;

		x = xt;
		y = yt;

		iter++;
	}

	return iter;
}

// Compute the pixels in the rows assigned to this worker.
static void *compute_region(void *arg)
{
	const struct image_region *region = arg;
	imgRawImage *img = region->image;
	unsigned int width = img->width;
	unsigned int height = img->height;
	int max = region->max_iterations;

	for (unsigned int j = region->first_row; j < region->end_row; j++) {
		for (unsigned int i = 0; i < width; i++) {
			// Determine the point in x,y space for that pixel.
			double x = region->xmin + i*(region->xmax-region->xmin)/width;
			double y = region->ymin + j*(region->ymax-region->ymin)/height;

			// Compute the iterations at that point.
			int iters = iterations_at_point(x,y,max);

			// Set the pixel in the bitmap.
			setPixelCOLOR(img,i,j,iteration_to_color(iters,max));
		}
	}
	return NULL;
}

static int compute_image(imgRawImage *img, double xmin, double xmax,
			 double ymin, double ymax, int max, int thread_count)
{
	pthread_t threads[MAX_THREADS];
	struct image_region regions[MAX_THREADS];
	unsigned int rows_per_thread = img->height / thread_count;
	unsigned int extra_rows = img->height % thread_count;
	unsigned int next_row = 0;
	int started = 0;

	// Give any remaining rows to the first workers. Each row has one writer.
	for (; started < thread_count; started++) {
		unsigned int end_row = next_row + rows_per_thread;
		if ((unsigned int)started < extra_rows) {
			end_row++;
		}
		regions[started] = (struct image_region){
			.image = img,
			.xmin = xmin, .xmax = xmax,
			.ymin = ymin, .ymax = ymax,
			.max_iterations = max,
			.first_row = next_row, .end_row = end_row
		};
		int result = pthread_create(&threads[started], NULL, compute_region, &regions[started]);
		if (result != 0) {
			fprintf(stderr, "pthread_create: %s\n", strerror(result));
			break;
		}
		next_row = end_row;
	}

	// Wait for every started worker, including after a partial launch failure.
	for (int i = 0; i < started; i++) {
		int result = pthread_join(threads[i], NULL);
		if (result != 0) {
			fprintf(stderr, "pthread_join: %s\n", strerror(result));
			exit(EXIT_FAILURE);
		}
	}
	return started == thread_count ? 0 : -1;
}


// Convert a iteration number to a color.
// Here, we just scale to gray with a maximum of imax.
// Modify this function to make more interesting colors.
int iteration_to_color( int iters, int max )
{
	int color = 0xFFFFFF*iters/(double)max;
	return color;
}


// Show help message
void show_help()
{
	printf("Use: mandel [options]\n");
	printf("Where options are:\n");
	printf("-m <max>    The maximum number of iterations per point. (default=1000)\n");
	printf("-t <count>  Threads per image, 1 to %d. (default=1)\n", MAX_THREADS);
	printf("-x <coord>  X coordinate of image center point. (default=0)\n");
	printf("-y <coord>  Y coordinate of image center point. (default=0)\n");
	printf("-s <scale>  Scale of the image in Mandlebrot coordinates (X-axis). (default=4)\n");
	printf("-W <pixels> Width of the image in pixels. (default=1000)\n");
	printf("-H <pixels> Height of the image in pixels. (default=1000)\n");
	printf("-o <file>   Set output file. (default=mandel.jpg)\n");
	printf("-h          Show this help text.\n");
	printf("\nSome examples are:\n");
	printf("mandel -x -0.5 -y -0.5 -s 0.2\n");
	printf("mandel -x -.38 -y -.665 -s .05 -m 100\n");
	printf("mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n\n");
}
