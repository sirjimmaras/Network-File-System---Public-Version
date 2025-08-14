CLEAN ENVIROMENT:
killall nfs_client nfs_manager
echo "pull content" > /source/testfile.txt
echo "push content" > /source/pushfile.txt



PUSH / PULL:
killall nfs_client nfs_manager
mkdir -p /source /target
echo "pull content" > /source/testfile.txt
echo "push content" > /source/pushfile.txt
echo "/source@127.0.0.1:8000 /target@127.0.0.1:8080" > config.txt
./bin/nfs_client -p 8000 -d /source -l client1.log &
./bin/nfs_client -p 8080 -d /target -l client2.log &
./bin/nfs_manager -l manager.log -c config.txt -n 5 -p 8035 -b 10 &
`sleep 5`
cat /target/testfile.txt  # Should show "pull content"
diff /source/testfile.txt /target/testfile.txt  # Should show no differences
cat /target/pushfile.txt  # Should show "push content"
diff /source/pushfile.txt /target/pushfile.txt  # Should show no differences
cat manager.log

results:
dimitrios@DESKTOP-PTQNA5G:~/2024/syspro/ask2/hw2-sirjimmaras$ cat /target/testfile.txt
pull content
dimitrios@DESKTOP-PTQNA5G:~/2024/syspro/ask2/hw2-sirjimmaras$ cat /target/pushfile.txt
push content
dimitrios@DESKTOP-PTQNA5G:~/2024/syspro/ask2/hw2-sirjimmaras$ cat manager.log
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Oura arxikopoihthike me megethos 10
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Worker pool me 5 threads
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Added file: /source@127.0.0.1:8000 -> /target@127.0.0.1:8080
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Processing task 0x5fe2f4c7a520, pair 0x5fe2f4c7b540, op PULL, filename pushfile.txt
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Added file: /source@127.0.0.1:8000 -> /target@127.0.0.1:8080
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Processing task 0x5fe2f4c7d760, pair 0x5fe2f4c7e780, op PULL, filename testfile.txt
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Config fortwthike me 1 zeugaria
[2025-06-01 11:27:36] [2025-06-01 11:27:36] LIST start for /source
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PULL SUCCESS 13 bytes pulled
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PULL DEBUG Closing target_fd=4
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PULL DEBUG Closing fd=6
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PULL DEBUG Freeing task->pair=0x5fe2f4c7b540
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PULL DEBUG Freeing task=0x5fe2f4c7a520
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/testfile.txt@127.0.0.1:8000 /target/testfile.txt@127.0.0.1:8080 12665 PULL SUCCESS 13 bytes pulled
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/testfile.txt@127.0.0.1:8000 /target/testfile.txt@127.0.0.1:8080 12665 PULL DEBUG Closing target_fd=8
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/testfile.txt@127.0.0.1:8000 /target/testfile.txt@127.0.0.1:8080 12665 PULL DEBUG Closing fd=5
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/testfile.txt@127.0.0.1:8000 /target/testfile.txt@127.0.0.1:8080 12665 PULL DEBUG Freeing task->pair=0x5fe2f4c7e780
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/testfile.txt@127.0.0.1:8000 /target/testfile.txt@127.0.0.1:8080 12665 PULL DEBUG Freeing task=0x5fe2f4c7d760
[2025-06-01 11:27:36] [2025-06-01 11:27:36] LIST received: pushfile.txt
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Added file: /source/pushfile.txt@127.0.0.1:8000 -> /target/pushfile.txt@127.0.0.1:8080
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Added push file: /source/pushfile.txt@127.0.0.1:8000 -> /target/pushfile.txt@127.0.0.1:8080
[2025-06-01 11:27:36] [2025-06-01 11:27:36] LIST received: testfile.txt
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Processing task 0x5fe2f4c7d760, pair 0x5fe2f4c7e780, op PUSH, filename pushfile.txt
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Added file: /source/testfile.txt@127.0.0.1:8000 -> /target/testfile.txt@127.0.0.1:8080
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Processing task 0x5fe2f4c7a520, pair 0x5fe2f4c7b540, op PULL, filename pushfile.txt
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PUSH DEBUG Sending: PUSH /target/pushfile.txt -1
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Processing task 0x5fe2f4c809a0, pair 0x5fe2f4c819c0, op PULL, filename testfile.txt
[2025-06-01 11:27:36] [2025-06-01 11:27:36] LIST received: .
[2025-06-01 11:27:36] [2025-06-01 11:27:36] LIST complete for /source
[2025-06-01 11:27:36] [2025-06-01 11:27:36] Server socket sto port 8035
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PULL SUCCESS 13 bytes pulled
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/testfile.txt@127.0.0.1:8000 /target/testfile.txt@127.0.0.1:8080 12665 PULL SUCCESS 13 bytes pulled
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PUSH DEBUG Received: 0 OK

[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PULL DEBUG Closing target_fd=9
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PUSH DEBUG Sending: PUSH /target/pushfile.txt 13
[2025-06-01 11:27:36] [2025-06-01 11:27:36] /source/pushfile.txt@127.0.0.1:8000 /target/pushfile.txt@127.0.0.1:8080 12665 PULL DEBUG Closing fd=6
dimitrios@DESKTOP-PTQNA5G:~/2024/syspro/ask2/hw2-sirjimmaras$ 







NEW TEST:

Checking target files:
pushfile.txt
testfile.txt

pull content
0a1
> 
push content
Manager log:
[2025-06-03 16:04:08] Oura arxikopoihthike me megethos 10
[2025-06-03 16:04:08] Worker pool me 5 threads
[2025-06-03 16:04:08] Added file: /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source@127.0.0.1:8000 -> /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target@127.0.0.1:8080
[2025-06-03 16:04:08] Processing task 0x63fd9fb2a540, pair 0x63fd9fb2b560, op PULL, filename pushfile.txt
[2025-06-03 16:04:08] Processing task 0x63fd9fb2d780, pair 0x63fd9fb2e7a0, op PULL, filename testfile.txt
[2025-06-03 16:04:08] Added file: /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source@127.0.0.1:8000 -> /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target@127.0.0.1:8080
[2025-06-03 16:04:08] Config fortwthike me 1 zeugaria
[2025-06-03 16:04:08] LIST start for /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL SUCCESS 14 bytes pulled
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL DEBUG Kleinw fd=7
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL DEBUG Kleinw target_fd=5
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL SUCCESS 14 bytes pulled
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL DEBUG Eleutherwnw task->pair=0x63fd9fb2e7a0
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL DEBUG Eleutherwnw task=0x63fd9fb2d780
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL DEBUG Kleinw fd=6
[2025-06-03 16:04:08] LIST received: pushfile.txt
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL DEBUG Kleinw target_fd=8
[2025-06-03 16:04:08] Added file: /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 -> /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080
[2025-06-03 16:04:08] Processing task 0x63fd9fb2d780, pair 0x63fd9fb2e7a0, op PULL, filename pushfile.txt
[2025-06-03 16:04:08] Added push file: /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 -> /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080
[2025-06-03 16:04:08] LIST received: testfile.txt
[2025-06-03 16:04:08] Processing task 0x63fd9fb309c0, pair 0x63fd9fb319e0, op PUSH, filename pushfile.txt
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL DEBUG Eleutherwnw task->pair=0x63fd9fb2b560
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL DEBUG Eleutherwnw task=0x63fd9fb2a540
[2025-06-03 16:04:08] Added file: /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 -> /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080
[2025-06-03 16:04:08] Processing task 0x63fd9fb33c00, pair 0x63fd9fb34c20, op PULL, filename testfile.txt
[2025-06-03 16:04:08] LIST received: .
[2025-06-03 16:04:08] LIST complete for /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source
[2025-06-03 16:04:08] Server socket sto port 8035
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL SUCCESS 14 bytes pulled
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL DEBUG Kleinw fd=7
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL SUCCESS 14 bytes pulled
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL DEBUG Kleinw fd=5
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL DEBUG Kleinw target_fd=9
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL DEBUG Eleutherwnw task->pair=0x63fd9fb34c20
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/testfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/testfile.txt@127.0.0.1:8080 17401 PULL DEBUG Eleutherwnw task=0x63fd9fb33c00
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL DEBUG Kleinw target_fd=6
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL DEBUG Eleutherwnw task->pair=0x63fd9fb2e7a0
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PULL DEBUG Eleutherwnw task=0x63fd9fb2d780
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Sending: PUSH /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt -1
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Received: 0 OK

[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Sending: PUSH /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt 13
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Received: 0 OK

[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Sending: PUSH /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt 0
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Received: 0 OK

[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH SUCCESS 13 bytes pushed
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Kleinw fd=10
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Kleinw source_fd=5
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Eleutherwnw task->pair=0x63fd9fb319e0
[2025-06-03 16:04:08] /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/source/pushfile.txt@127.0.0.1:8000 /home/dimitrios/2024/syspro/ask2/hw2-sirjimmaras/target/pushfile.txt@127.0.0.1:8080 17401 PUSH DEBUG Eleutherwnw task=0x63fd9fb309c0
Client2 log (target):
[2025-06-03 16:04:08] Akoume sto port 8080
[2025-06-03 16:04:08] Received: PUSH ./target/pushfile.txt
[2025-06-03 16:04:08] PUSH anoigma: ./target/pushfile.txt
[2025-06-03 16:04:08] Received: PUSH ./target/pushfile.txt
[2025-06-03 16:04:08] PUSH grafei: ./target/pushfile.txt (13 bytes)
[2025-06-03 16:04:08] Received: PUSH ./target/pushfile.txt
[2025-06-03 16:04:08] PUSH kleisimo: ./target/pushfile.txt

