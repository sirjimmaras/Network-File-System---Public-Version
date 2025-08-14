# Network File System (NFS) Assignment

## Περιγραφή

Αυτό το project είναι για τη δεύτερη εργασία που κάνει συγχρονισμό αρχείων μεταξύ απομακρυσμένων φακέλων. Περιλαμβάνει 3 προγράμματα:

    nfs_manager: Διαχειρίζεται τις εργασίες συγχρονισμού, επικοινωνεί με τους clients και δέχεται εντολές από την κονσόλα.

    nfs_console: Είναι το περιβάλλον για να δίνουμε εντολές (add, cancel, shutdown).

    nfs_client: Υλοποιεί τις λειτουργίες με τα αρχεία (LIST, PULL, PUSH) σε απομακρυσμένες μηχανές.

## Δομή Φακέλων

    include/: Περιέχει τα header αρχεία 

    src/: Περιέχει τα source αρχεία 

    bin/: Εδώ μπαίνουν τα εκτελέσιμα

    obj/: Εδώ μπαίνουν τα object αρχεία

    Makefile: Κάνει compile τα προγράμματα

## Compilation

    make

This compiles nfs_manager, nfs_console, and nfs_client into the bin/ directory.

## Εκτέλεση

    nfs_manager: ./bin/nfs_manager -l manager.log -c config.txt -n 5 -p 8035 -b 10 &

    nfs_console: ./bin/nfs_console -l console.log -h 127.0.0.1 -p 8035 &

    nfs_client: ./bin/nfs_client -p 8000 -d ./source -l client1.log &

    π.χ.
    
        ./bin/nfs_client -p 8000 -d source -l client_source.log

        ./bin/nfs_client -p 8080 -d target -l client_target.log

        ./bin/nfs_manager -l manager.log -c config.txt -n 5 -p 8035 -b 10

        ./bin/nfs_console -l console.log -h 127.0.0.1 -p 803

    με βοηθητικά αρχεία

        mkdir -p ./source ./target
        echo "pull content" > ./source/testfile.txt
        echo "push content" > ./source/pushfile.txt
        echo "$PWD/source@127.0.0.1:8000 $PWD/target@127.0.0.1:8080" > config.txt


## Σχεδιασμός

    SyncInfo: Χρησιμοποιώ πίνακα για να αποθηκεύω τα ζευγάρια φακέλων, αρκεί για μικρά config.

    Task Queue: Ουρά με mutex και condition variables για thread safety.

    Threads: Χρησιμοποιώ worker threads για τον συγχρονισμό.

    Sockets: TCP sockets για επικοινωνία μεταξύ προγραμμάτων.

    Σφάλματα: Χειρισμός με strerror(errno) και καταγραφή σε log files

## Λεπτομέρειες Task Queue

Η ουρά (TaskQueue) κρατάει δουλειές (Tasks) για συγχρονισμό αρχείων (PULL ή PUSH). Κάθε δουλειά έχει ένα SyncInfo (ζευγάρι φακέλων) και το όνομα του αρχείου. Η ουρά είναι thread-safe με mutex για να μην μπερδεύονται τα threads και condition variables (not_empty, not_full) για να περιμένουν όταν η ουρά είναι άδεια ή γεμάτη. Οι worker threads παίρνουν δουλειές από την ουρά και (προς το παρόν) τυπώνουν πληροφορίες, ενώ αργότερα θα κάνουν PULL/PUSH.

Δοκιμάστηκε με test πρόγραμμα που βάζει 6 δουλειές (3 PULL, 3 PUSH) από 2 producer threads και τις επεξεργάζονται 2 worker threads. Η ουρά δούλεψε σωστά χωρίς crashes και με σωστό χειρισμό του max μεγέθους (5).

Άλλαξα πολλά sprintf με strncat για λόγους truncation, γιατί ο compiler έβγαζε warning ότι και να έκανα.

Δοκιμάστηκαν και οι εντολές add/cancel/shutdown. Η add δούλεψε σωστά χωρίς crashes, οι cancel και shutdown όχι πάντα.

## Log File Format

    Manager Log: [TIMESTAMP] [SOURCE] [TARGET] [THREAD_PID] [OPERATION] [RESULT] [DETAILS]

    Console Log: [TIMESTAMP] Command ...