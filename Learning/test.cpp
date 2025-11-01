//Mutual exclusion using pthread_mutex

#include <iostream>
#include <pthread.h>

const int NUM_THREADS = 5;
const int NUM_INCREMENTS = 10000;

//Shared variable
int count = 0;

//Mutex to enforce mutual exclusion
pthread_mutex_t mutex;

//Function to be run by each thread
void* increment_count (void* arg){
    for (int i = 0; i < NUM_INCREMENTS; i++){
        //Lock the mutex before modifying the shared var
        pthread_mutex_lock(&mutex);

        //Increment shared var
        count++;

        //unlock mutex
        pthread_mutex_unlock(&mutex);
    }

    return nullptr;
}

int main(){
    pthread_mutex_init(&mutex, nullptr);

    //Array to hold thread identities
    pthread_t threads[NUM_THREADS];

    //Create the threads
    for (int i = 0; i < NUM_THREADS; i++){
        pthread_create(&threads[i], nullptr, increment_count, nullptr);
    }

    //Wait for threads to finish
    for (int i = 0; i < NUM_THREADS; i++){
        pthread_join(threads[i], nullptr);
    }

    //Destroy the mutex
    pthread_mutex_destroy(&mutex);

    //Display the final value of count
    std::cout << "Final Count: " << count << std::endl;

    return 0;
}