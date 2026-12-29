/* La PSP ha poca memoria: qui stanno SDL, l'immagine e il suono. */
unsigned int _newlib_heap_size_user = 8 * 1024 * 1024;
unsigned int _main_thread_stack_size = 512 * 1024;
