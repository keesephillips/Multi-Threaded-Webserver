#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <assert.h>
#include <time.h>
#include <errno.h>
#include <signal.h>

#include "webserver.h"

#define MAX_REQUEST 10

sem_t sem_full, sem_empty;
pthread_t *worker;
pthread_mutex_t mutex;
int sock, *retval, counter = 0;
static int cleanup_pop_arg = 0, cnt = 0;
int request[MAX_REQUEST];

void *listenerThread(void *args);
void *workerThread(void *args);
void cleanup_handler(void *args);
void multi_threaded_server(int sock, int n_thread);
void single_threaded_server(int sock);

void *listenerThread(void *args)
{
	int s;
	do
	{
		s = accept(sock, NULL, NULL);
		if (s < 0)
		{
			continue;
		} // if

		if (sem_wait(&sem_empty))
		{
			perror("Sem Wait");
		} // if

		pthread_mutex_lock(&mutex);
		request[counter] = s;
		counter++;
		printf("[Listener] Posted Request %d\n", counter);
		pthread_mutex_unlock(&mutex);

		if (sem_post(&sem_full))
		{
			perror("Sem Post");
		} // if

	} while (1);
} // void *listenerThread(void *args)

void *workerThread(void *args)
{
	int index = *(int *)args;

	printf("[Worker tid %d] Successfully Created\n", index);

	pthread_cleanup_push(cleanup_handler, args);

	while (retval[index] != EBUSY)
	{
		int localCounter = 0;

		if (sem_wait(&sem_full))
		{
			perror("Sem Wait");
		} // if

		pthread_mutex_lock(&mutex);

		if (counter > 0)
		{
			counter--;
			localCounter = counter;

			pthread_mutex_unlock(&mutex);

			if (sem_post(&sem_empty))
			{
				perror("Sem Post");
			} // if

			process(request[localCounter]);
		} // if

		else
		{
			pthread_mutex_unlock(&mutex);

			if (sem_post(&sem_empty))
			{
				perror("Sem Post");
			} // if
		}	  // if

		printf("[Worker tid %d] Finished Execution\n", index);
	} // while

	pthread_cleanup_pop(cleanup_pop_arg);
	return;
} // void *workerThread(void *args)

void multi_threaded_server(int sock, int n_thread)
{
	/* Initialize mutex lock and semaphores */
	pthread_mutex_init(&mutex, NULL);

	sem_init(&sem_full, 0, 0);
	sem_init(&sem_empty, 0, MAX_REQUEST);

	/* Create a listener thread and "n_thread" worker threads. */
	worker = (pthread_t *)malloc((n_thread + 1) * sizeof(pthread_t));
	retval = (int *)malloc((n_thread + 1) * sizeof(int));

	pthread_t listener;
	int i, rc, thread_number = 0;

	rc = pthread_create(&listener, NULL, (void *)listenerThread, NULL);
	assert(rc == 0);

	for (i = 0; i < n_thread; i++)
	{
		int *param = malloc(sizeof(int));
		*param = i;

		if (pthread_create(&worker[i], NULL, &workerThread, param) != 0)
		{
			perror("Create");
		} // if
	}	  // for

	rc = pthread_join(listener, NULL);
	assert(rc == 0);

	for (i = 0; i < n_thread; i++)
	{
		int *param = malloc(sizeof(int));
		*param = i;
		if (pthread_tryjoin_np(worker[i], &retval[*param]) != 0)
		{
			perror("Join");
		} // if
	}	  // for

	printf("Server Exiting...\n");

	free(worker);
	free(retval);

	sem_destroy(&sem_empty);
	sem_destroy(&sem_full);

	pthread_mutex_destroy(&mutex);
} // void multi_threaded_server(int sock, int n_thread)

void cleanup_handler(void *args)
{
	int index = *(int *)args;
	int *param = malloc(sizeof(int));
	*param = index;

	printf("[Worker tid %d] Cleanup Handler Called!\n", index);

	pthread_t newThread;
	retval[index] = 0;

	if (pthread_create(&newThread, NULL, &workerThread, param) != 0)
	{
		perror("Create");
	} // if

	if (pthread_tryjoin_np(newThread, &retval[index]) != 0)
	{
		perror("Join");
	} // if

	cnt = 0;
} // void cleanup_handler(void *args)

void single_threaded_server(int sock)
{
	int s;

	while (1)
	{
		s = accept(sock, NULL, NULL);
		if (s < 0)
		{
			break;
		} // if
		process(s);
	} // while
} // void single_threaded_server(int sock)

int main(int argc, char *argv[])
{
	int i;
	int n_thread;
	/* Random seed */
	srand(getpid() + time(NULL));

	/* Set # of worker thread */
	n_thread = 0;
	if (argc > 1)
	{
		n_thread = atoi(argv[1]);
		if (n_thread > 100)
		{
			n_thread = 100;
		} // if
		if (n_thread < 0)
		{
			fprintf(stderr, "usage: ./webserver (#_of_threads) (crash_rate(%))\n");
		} // if
	}	  // if

	/* Set crash rate */
	if (n_thread > 0 && argc > 2)
	{
		CRASH = atoi(argv[2]);
		if (CRASH > 30)
		{
			CRASH = 30;
		} // if
		if (CRASH < 0)
		{
			fprintf(stderr, "usage: ./webserver (#_of_threads) (crash_rate(%))\n");
		} // if
		printf("[pid %d] CRASH RATE = %d\%\n", getpid(), CRASH);
	} // if

	/* Initialize a socket */
	sock = binding_and_listen();

	/* start the server */
	if (n_thread == 0)
	{
		single_threaded_server(sock);
	} // if
	else
	{
		multi_threaded_server(sock, n_thread);
	} // if
	close(sock);

	return 0;
} // int main(int argc, char *argv[])
