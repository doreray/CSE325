#include <iostream>
#include <pthread.h>

//Mutex
pthread_mutex_t mutex;

//Global var
int count = 0;
const int THREADS_COUNT = 5;
const int NUM_INCREMENTS = 100000;


void* increment_count (void* arg){
    for (int i = 0; i < NUM_INCREMENTS; i++){
        pthread_mutex_lock(&mutex);

        count++;

        pthread_mutex_unlock(&mutex);
    }

    return nullptr;
}

int main(){
    pthread_mutex_init(&mutex, nullptr);

    pthread_t threads[THREADS_COUNT];

    for (int i = 0; i < THREADS_COUNT; i++){
        pthread_create(&threads[i], nullptr, increment_count, nullptr);
    }

    //Wait for every thread to finish
    for (int i = 0; i < THREADS_COUNT; i++){
        pthread_join(threads[i], nullptr);
    }

    pthread_mutex_destroy(&mutex);

    std::cout << "Final Count: " << count << std::endl;

    return 0;
}