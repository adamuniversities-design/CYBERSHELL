### 1 - Description du projet :

Notre shell **ocsh** est un interpréteur de commandes dont le fonctionnement et majoritairement basé sur celui de **Bash**. Entièrement codé en C, il est capable d'exécuter la majorité des tâches que l'on attendrait d'un interpréteur standard *(ex : Creation et gestion des fichiers et répertoires, Lecture et écriture de données en exploitant les redirections, Administration du système, etc.)*.



Ci-dessous vous trouverez les instructions d'exécution de ocsh.



### 2 - Instructions d'exécution :

Le dépôt GitHub contient le code source ocsh.c que vous allez rendre executable, et ensuite au choix, soit exécuter directement ou assigner en tant que shell par défaut de votre utilisateur.


**! Pour simplifier les étapes suivantes, il est recommandé de déplacer le code source ocsh.c vers votre répertoire personnel !**


1. Ouvrez votre terminal et déplacez vous vers le repertoire contenant le code source 
2. Vérifier le compilateur avec la commande suivante : '**gcc --version**', si il n'est pas installé au niveau de votre système, utilisez les commandes suivantes pour l'installer puis revérifiez : '**sudo apt update**' puis '**sudo apt install gcc**'
3. Tapez la commande suivante pour compiler le code source et le rendre executable : '**gcc ocsh.c -o ocsh**'
4. Enfin, vous pouvez executer ocsh directement au sein de votre shell en tapant : '**./ocsh**'


Pour quitter ocsh, il suffit de taper la commande '**quit**'.


Si vous souhaitez plutôt assigner ocsh en tant que shell par defaut de votre utilisateur, voici les instructions : 
1. Ajoutez ocsh à la liste des shells de votre système : **echo /chemin/complet/de/ocsh | sudo tee -a /etc/shells**
2. Verifiez qu'il ait bien été ajouté : **cat /etc/shells**
3. Changez votre shell par défaut : **chsh -s /chemin/complet/de/ocsh**
4. Deconnectez vous de votre session utilisateur et reconnectez vous pour appliquer le changement.


Pour revenir à votre ancien shell, voici les instructions :
1. Verifiez le chemin de votre shell : **which 'nom du shell'**
2. Changez votre shell par défaut : **chsh -s /chemin/de/votre/shell**
3. Si la commande 2 ne fonctionne pas, utilisez plutôt : **sudo usermod --shell /chemin/de/votre/shell 'votre nom d'utilisateur'**