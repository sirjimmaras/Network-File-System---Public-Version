TO RUN TEST:

gcc -Iinclude src/utils.c src/test_sockets.c -o bin/test_sockets -pthread

./bin/test_sockets


MORE TEST:

gcc -Iinclude src/utils.c src/test_client.c -o bin/test_client -pthread

echo "This is a test" > /tmp/testfile

./bin/nfs_client -p 8000


AND EVEN MORE TEST:

mkdir bin

gcc -Wall -Wextra -I./include -pthread -DTEST_QUEUE src/queue.c src/utils.c -o bin/test_queue

./bin/test_queue


NFS MNGR TEST

gcc -Wall -Wextra -I./include -pthread src/nfs_manager.c src/queue.c src/utils.c -o bin/nfs_manager

./bin/nfs_client -p 8000

./bin/nfs_manager -l manager.log -c config.txt -n 2 -p 8035 -b 5


FILE TRANSFER TEST

./bin/nfs_client -p 8000

./bin/nfs_client -p 8000

./bin/nfs_manager -l manager.log -c config.txt -n 5 -p 9000 -b 10

