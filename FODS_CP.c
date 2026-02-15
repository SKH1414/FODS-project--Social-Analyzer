#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>


#define MAX_NAME 30
#define MAX_POST 200
#define MAX_INTERESTS 5
#define MAX_USERS 100
#define SAVE_FILE "mininsta.dat"
#define HASH_TABLE_SIZE 101



typedef struct Post {
    char content[MAX_POST];
    int likes;
    time_t timestamp;
    struct Post* next;
} Post;

typedef struct Friend {
    int friendIndex;
    struct Friend* next;
} Friend;

typedef struct User {
    char name[MAX_NAME];
    char interests[MAX_INTERESTS][20];
    Post* posts;
    Friend* friends;
    int postCount;
    int friendCount;
} User;




typedef struct PostRef {
    int userIdx;
    Post* postPtr;
    struct PostRef* next;
} PostRef;


typedef struct TagNode {
    char tag[MAX_NAME];
    PostRef* posts;     // Linked list of posts with this tag
    struct TagNode* next; // For collision chaining
} TagNode;

// ---- Global Variables ----

User users[MAX_USERS];
int userCount = 0;
TagNode* tagHashTable[HASH_TABLE_SIZE]; // The hash table

// ---- Function Prototypes ----

// Core Features
int findUser(char* name);
void addUser();
void userAddFriend(int userIdx);
void createPost(int userIdx);
void likePost();

// Utility & View Functions
void viewUsers();
void viewUserPosts(int userIdx);
void viewTrendingPosts();
void mostConnectedUser();
void printMenu();

// File & Memory Management
void saveDataToFile();
void loadDataFromFile();
void cleanup();
void freeHashTable();

// Enhanced Feature Prototypes
void suggestFriends(int userIdx);
void viewMyFeed(int userIdx);
void viewPostsByTag();
unsigned int hash(char* str);
void initHashTable();
void parseAndAddTags(Post* post, int userIdx);

// ---- Main Function ----

int main() {
    int choice;
    printf("Welcome to Mini Instagram in C\n");

    initHashTable(); // Initialize hash table
    loadDataFromFile(); // Load data (and rebuild hash table)

    while (1) {
        printMenu();
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number.\n");
            while (getchar() != '\n');
            continue;
        }
        getchar(); // consume the newline char

        // Handle functions that require a logged-in user
        int userIdx = -1;
        char name[MAX_NAME];
        if (choice >= 2 && choice <= 4 || choice == 9 || choice == 10) {
            printf("Enter your username: ");
            fgets(name, MAX_NAME, stdin);
            name[strcspn(name, "\n")] = 0;
            userIdx = findUser(name);

            if (userIdx == -1 && choice != 1) { // Allow case 1
                printf("User not found.\n");
                continue;
            }
        }

        switch (choice) {
            case 1:
                addUser();
                break;
            case 2:
                userAddFriend(userIdx);
                break;
            case 3:
                createPost(userIdx);
                break;
            case 4:
                likePost(); // likePost now finds user to like
                break;
            case 5:
                viewUsers();
                break;
            case 6:
                viewTrendingPosts();
                break;
            case 7:
                mostConnectedUser();
                break;
            case 8:
                viewPostsByTag();
                break;
            case 9:
                suggestFriends(userIdx);
                break;
            case 10:
                viewMyFeed(userIdx);
                break;
            case 11: // Was 8
                printf("Saving data...\n");
                saveDataToFile();
                printf("Cleaning up memory...\n");
                cleanup();
                printf("Exiting program.\n");
                exit(0);
                break;
            default:
                printf("Invalid choice, try again.\n");
        }
    }
    return 0;
}

// ---- Menu and Utility Functions ----

void printMenu() {
    printf("\n--- Mini Instagram Menu ---\n");
    printf("1. Create Profile\n");
    printf("2. Add Friend\n");
    printf("3. Create Post\n");
    printf("4. Like Post\n");
    printf("5. View All Users\n");
    printf("6. View Trending Post\n");
    printf("7. View Most Connected User\n");
    printf("8. View Posts by Tag (#)\n");
    printf("9. Suggest Friends\n");
    printf("10. View My Feed (Friends' Posts)\n");
    printf("11. Save and Exit\n");
}

int findUser(char* name) {
    for (int i = 0; i < userCount; i++) {
        if (strcmp(users[i].name, name) == 0) return i;
    }
    return -1;
}

// ---- Core Feature Functions ----

void addUser() {
    if (userCount >= MAX_USERS) {
        printf("Maximum number of users reached.\n");
        return;
    }
    char name[MAX_NAME];
    printf("Enter username: ");
    fgets(name, MAX_NAME, stdin);
    name[strcspn(name, "\n")] = 0;

    if (findUser(name) != -1) {
        printf("Username already exists.\n");
        return;
    }

    User newUser;
    strcpy(newUser.name, name);
    newUser.posts = NULL;
    newUser.friends = NULL;
    newUser.postCount = 0;
    newUser.friendCount = 0;

    printf("Enter up to 5 interests (press ENTER to skip):\n");
    int i;
    for (i = 0; i < MAX_INTERESTS; i++) {
        printf("Interest %d: ", i + 1);
        fgets(newUser.interests[i], 20, stdin);
        newUser.interests[i][strcspn(newUser.interests[i], "\n")] = 0;
        if (strlen(newUser.interests[i]) == 0) break;
    }
    for (int j = i; j < MAX_INTERESTS; j++) {
        newUser.interests[j][0] = '\0';
    }

    users[userCount] = newUser;
    userCount++;
    printf("Profile created for %s\n", name);
}

void userAddFriend(int userIdx) {
    if (userCount <= 1) {
         printf("Not enough users to add friends.\n");
        return;
    }
    char friendName[MAX_NAME];
    printf("Enter friend's username to add: ");
    fgets(friendName, MAX_NAME, stdin);
    friendName[strcspn(friendName, "\n")] = 0;

    int friendIdx = findUser(friendName);
    if (friendIdx == -1) {
        printf("That user does not exist.\n");
        return;
    }
    if (friendIdx == userIdx) {
        printf("Cannot add yourself as a friend.\n");
        return;
    }
    Friend* f = users[userIdx].friends;
    while (f != NULL) {
        if (f->friendIndex == friendIdx) {
            printf("Already friends.\n");
            return;
        }
        f = f->next;
    }
    Friend* newFriend1 = malloc(sizeof(Friend));
    newFriend1->friendIndex = friendIdx;
    newFriend1->next = users[userIdx].friends;
    users[userIdx].friends = newFriend1;
    users[userIdx].friendCount++;

    Friend* newFriend2 = malloc(sizeof(Friend));
    newFriend2->friendIndex = userIdx;
    newFriend2->next = users[friendIdx].friends;
    users[friendIdx].friends = newFriend2;
    users[friendIdx].friendCount++;

    printf("Friendship added between %s and %s\n", users[userIdx].name, users[friendIdx].name);
}

void createPost(int userIdx) {
    char postContent[MAX_POST];
    printf("Create a post (max %d chars). Use #tags to categorize.\n", MAX_POST - 1);
    fgets(postContent, MAX_POST, stdin);
    postContent[strcspn(postContent, "\n")] = 0;

    Post* newPost = malloc(sizeof(Post));
    strcpy(newPost->content, postContent);
    newPost->likes = 0;
    newPost->timestamp = time(NULL); // Set timestamp
    newPost->next = users[userIdx].posts;
    users[userIdx].posts = newPost;
    users[userIdx].postCount++;

    // Parse and add tags to hash table
    parseAndAddTags(newPost, userIdx);

    printf("Post added for user %s\n", users[userIdx].name);
}

void likePost() {
    char username[MAX_NAME];
    printf("Enter the username whose post you want to like: ");
    fgets(username, MAX_NAME, stdin);
    username[strcspn(username, "\n")] = 0;

    int uIdx = findUser(username);
    if (uIdx == -1) {
        printf("User not found.\n");
        return;
    }
    if (users[uIdx].postCount == 0) {
        printf("User has no posts.\n");
        return;
    }

    printf("Posts of %s:\n", username);
    viewUserPosts(uIdx);

    int choice;
    printf("Enter post number to like: ");
    scanf("%d", &choice);
    getchar();

    if (choice < 1 || choice > users[uIdx].postCount) {
        printf("Invalid post number.\n");
        return;
    }
    Post* p = users[uIdx].posts;
    for (int j = 1; j < choice; j++) {
        p = p->next;
    }
    p->likes++;
    printf("Post liked successfully!\n");
}

// ---- View Functions ----

void viewUserPosts(int userIdx) {
    if (users[userIdx].postCount == 0) {
        printf("  User has no posts.\n");
        return;
    }

    Post* p = users[userIdx].posts;
    int i = 1;
    while (p != NULL) {
        char timeStr[30];
        // Convert timestamp to readable string
        strftime(timeStr, 30, "%Y-%m-%d %H:%M", localtime(&p->timestamp));
        printf("  %d. \"%s\" (Likes: %d) [%s]\n", i, p->content, p->likes, timeStr);
        p = p->next;
        i++;
    }
}

void viewUsers() {
    if (userCount == 0) {
        printf("No users available.\n");
        return;
    }
    printf("--- Users and Posts ---\n");
    for (int i = 0; i < userCount; i++) {
        printf("User: %s | Interests: ", users[i].name);
        int interestCount = 0;
        for (int j = 0; j < MAX_INTERESTS; j++) {
            if (strlen(users[i].interests[j]) > 0) {
                printf("%s ", users[i].interests[j]);
                interestCount++;
            }
        }
        if (interestCount == 0) printf("None");

        printf("\nFriends (%d): ", users[i].friendCount);
        Friend* f = users[i].friends;
        if (f == NULL) printf("None");
        while (f != NULL) {
            printf("%s ", users[f->friendIndex].name);
            f = f->next;
        }

        printf("\nPosts (%d):\n", users[i].postCount);
        viewUserPosts(i);
        printf("-----------------------\n");
    }
}

void viewTrendingPosts() {
    int maxLikes = -1;
    char user[MAX_NAME];
    char post[MAX_POST];
    int found = 0;

    for (int i = 0; i < userCount; i++) {
        Post* p = users[i].posts;
        while (p != NULL) {
            if (p->likes > maxLikes) {
                maxLikes = p->likes;
                strcpy(user, users[i].name);
                strcpy(post, p->content);
                found = 1;
            }
            p = p->next;
        }
    }
    if (found && maxLikes >= 0) {
        printf("Trending Post:\n\"%s\" by %s with %d likes\n", post, user, maxLikes);
    } else {
        printf("No posts available yet.\n");
    }
}

void mostConnectedUser() {
    if (userCount == 0) {
        printf("No users available.\n");
        return;
    }
    int maxFriends = -1;
    char name[MAX_NAME];
    strcpy(name, "N/A");
    for (int i = 0; i < userCount; i++) {
        if (users[i].friendCount > maxFriends) {
            maxFriends = users[i].friendCount;
            strcpy(name, users[i].name);
        }
    }
    if (maxFriends <= 0) {
         printf("No users have any friends yet.\n");
    } else {
        printf("Most connected user is %s with %d friends.\n", name, maxFriends);
    }
}

// ---- Hash Table Functions ----

/**
 * @brief Initializes the hash table to all NULL.
 */
void initHashTable() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        tagHashTable[i] = NULL;
    }
}

/**
 * @brief Simple djb2 hash function for strings.
 */
unsigned int hash(char* str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    return hash % HASH_TABLE_SIZE;
}

/**
 * @brief Parses tags from post content and adds them to the hash table.
 */
void parseAndAddTags(Post* post, int userIdx) {
    char contentCopy[MAX_POST];
    strcpy(contentCopy, post->content); // Copy to avoid modifying original

    char* token = strtok(contentCopy, " \t\n\r");
    while (token != NULL) {
        if (token[0] == '#') {
            char* tag = &token[1]; // Get string after '#'

            // Basic tag cleanup: remove trailing punctuation
            int len = strlen(tag);
            if (len == 0) continue;
            if (ispunct(tag[len - 1])) {
                tag[len - 1] = '\0';
            }

            if (strlen(tag) > 0) {
                // Add to hash table
                unsigned int index = hash(tag);

                // Find tag in chain
                TagNode* current = tagHashTable[index];
                while (current != NULL && strcmp(current->tag, tag) != 0) {
                    current = current->next;
                }

                if (current == NULL) { // Tag not found, create new TagNode
                    TagNode* newNode = malloc(sizeof(TagNode));
                    strcpy(newNode->tag, tag);
                    newNode->posts = NULL; // Init post list
                    newNode->next = tagHashTable[index]; // Add to head of chain
                    tagHashTable[index] = newNode;
                    current = newNode;
                }

                // Add post reference to this tag's post list
                PostRef* newRef = malloc(sizeof(PostRef));
                newRef->userIdx = userIdx;
                newRef->postPtr = post;
                newRef->next = current->posts; // Add to head
                current->posts = newRef;
            }
        }
        token = strtok(NULL, " \t\n\r");
    }
}

/**
 * @brief Asks for a tag and displays all posts with that tag.
 */
void viewPostsByTag() {
    char tag[MAX_NAME];
    printf("Enter tag to search for (without #): ");
    fgets(tag, MAX_NAME, stdin);
    tag[strcspn(tag, "\n")] = 0;

    if (strlen(tag) == 0) return;

    unsigned int index = hash(tag);
    TagNode* current = tagHashTable[index];

    // Find the tag in the collision chain
    while (current != NULL && strcmp(current->tag, tag) != 0) {
        current = current->next;
    }

    if (current == NULL || current->posts == NULL) {
        printf("No posts found with tag: #%s\n", tag);
        return;
    }

    printf("--- Posts tagged with #%s ---\n", tag);
    PostRef* p = current->posts;
    while (p != NULL) {
        char timeStr[30];
        strftime(timeStr, 30, "%Y-%m-%d %H:%M", localtime(&p->postPtr->timestamp));
        printf("\"%s\"\n  - by %s (Likes: %d) [%s]\n",
            p->postPtr->content,
            users[p->userIdx].name,
            p->postPtr->likes,
            timeStr);
        p = p->next;
    }
}

// ---- Graph/BFS Friend Suggestion ----

/**
 * @brief Suggests friends using BFS to find friends-of-friends.
 */
void suggestFriends(int userIdx) {
    printf("--- Friend Suggestions for %s ---\n", users[userIdx].name);

    // level[i] = 0 (user), 1 (friend), 2 (friend-of-friend), -1 (unvisited)
    int level[MAX_USERS];
    memset(level, -1, sizeof(level)); // Set all to -1

    // Simple array-based queue for BFS
    int queue[MAX_USERS];
    int front = 0, rear = 0;

    // Start BFS from the user
    queue[rear++] = userIdx;
    level[userIdx] = 0;

    int suggestionsFound = 0;

    while (front < rear) {
        int u = queue[front++]; // Dequeue

        // If we are at a friend-of-friend, don't explore further
        if (level[u] == 2) continue;

        // Iterate through all friends of u
        Friend* f = users[u].friends;
        while (f != NULL) {
            int v = f->friendIndex;
            if (level[v] == -1) { // If unvisited
                level[v] = level[u] + 1; // Set level
                queue[rear++] = v; // Enqueue

                if (level[v] == 2) {
                    // This is a friend-of-a-friend, suggest them!
                    printf("- %s\n", users[v].name);
                    suggestionsFound = 1;
                }
            }
            f = f->next;
        }
    }

    if (!suggestionsFound) {
        printf("No new friend suggestions at this time.\n");
    }
}

// ---- Feed Sorting Functions ----

/**
 * @brief Comparison function for qsort to sort posts by timestamp (descending).
 */
int comparePosts(const void* a, const void* b) {
    // We are sorting an array of POINTERS to posts
    Post* postA = (Post*)a;
    Post* postB = (Post*)b;

    // b - a for descending order (newest first)
    return difftime(postB->timestamp, postA->timestamp);
}

/**
 * @brief Gathers all posts from friends and sorts them by time.
 */
void viewMyFeed(int userIdx) {
    int totalPosts = 0;

    // 1. Count total posts from all friends
    Friend* f = users[userIdx].friends;
    while (f != NULL) {
        totalPosts += users[f->friendIndex].postCount;
        f = f->next;
    }

    if (totalPosts == 0) {
        printf("Your feed is empty. Add some friends or wait for them to post!\n");
        return;
    }

    // 2. Create a dynamic array of Post pointers
    Post** feedPosts = malloc(totalPosts * sizeof(Post*));
    if (feedPosts == NULL) {
        printf("Error allocating memory for feed.\n");
        return;
    }

    // 3. Populate the array
    int k = 0;
    f = users[userIdx].friends;
    while (f != NULL) {
        Post* p = users[f->friendIndex].posts;
        while (p != NULL) {
            feedPosts[k++] = p;
            p = p->next;
        }
        f = f->next;
    }

    // 4. Sort the array using qsort
    qsort(feedPosts, totalPosts, sizeof(Post*), comparePosts);

    // 5. Display the sorted feed
    printf("--- Your Feed (Newest First) ---\n");
    for (int i = 0; i < totalPosts; i++) {
        Post* p = feedPosts[i];

        // Find the author's name
        char authorName[MAX_NAME] = "Unknown";
        for(int j=0; j < userCount; j++) {
            Post* tempP = users[j].posts;
            int found = 0;
            while(tempP != NULL) {
                if (tempP == p) {
                    strcpy(authorName, users[j].name);
                    found = 1;
                    break;
                }
                tempP = tempP->next;
            }
            if(found) break;
        }

        char timeStr[30];
        strftime(timeStr, 30, "%Y-%m-%d %H:%M", localtime(&p->timestamp));
        printf("\"%s\"\n  - by %s (Likes: %d) [%s]\n\n",
            p->content, authorName, p->likes, timeStr);
    }

    // 6. Free the dynamic array
    free(feedPosts);
}

// ---- File & Memory Management ----

/**
 * @brief Saves the current state (all users, posts, friends) to a file.
 */
void saveDataToFile() {
    FILE* file = fopen(SAVE_FILE, "w");
    if (file == NULL) {
        printf("Error: Could not open file %s for writing.\n", SAVE_FILE);
        return;
    }

    fprintf(file, "%d\n", userCount);
    for (int i = 0; i < userCount; i++) {
        fprintf(file, "%s\n", users[i].name);
        for (int j = 0; j < MAX_INTERESTS; j++) {
            fprintf(file, "%s\n", users[i].interests[j]);
        }

        fprintf(file, "%d\n", users[i].postCount);
        Post* p = users[i].posts;
        while (p != NULL) {
            fprintf(file, "%s\n", p->content);
            fprintf(file, "%d\n", p->likes);
            fprintf(file, "%ld\n", p->timestamp); // Save timestamp
            p = p->next;
        }

        fprintf(file, "%d\n", users[i].friendCount);
        Friend* f = users[i].friends;
        while (f != NULL) {
            fprintf(file, "%d\n", f->friendIndex);
            f = f->next;
        }
    }
    fclose(file);
}

/**
 * @brief Loads the state from a file on program start.
 */
void loadDataFromFile() {
    FILE* file = fopen(SAVE_FILE, "r");
    if (file == NULL) {
        printf("No saved data found. Starting fresh.\n");
        return;
    }

    if (fscanf(file, "%d\n", &userCount) != 1) {
        printf("Error reading save file. Starting fresh.\n");
        fclose(file);
        userCount = 0;
        return;
    }

    for (int i = 0; i < userCount; i++) {
        users[i].posts = NULL;
        users[i].friends = NULL;

        fgets(users[i].name, MAX_NAME, file);
        users[i].name[strcspn(users[i].name, "\n")] = 0;

        for (int j = 0; j < MAX_INTERESTS; j++) {
            fgets(users[i].interests[j], 20, file);
            users[i].interests[j][strcspn(users[i].interests[j], "\n")] = 0;
        }

        fscanf(file, "%d\n", &users[i].postCount);
        for (int j = 0; j < users[i].postCount; j++) {
            Post* newPost = malloc(sizeof(Post));

            fgets(newPost->content, MAX_POST, file);
            newPost->content[strcspn(newPost->content, "\n")] = 0;

            fscanf(file, "%d\n", &newPost->likes);
            fscanf(file, "%ld\n", &newPost->timestamp); // Load timestamp

            // Add to head
            newPost->next = users[i].posts;
            users[i].posts = newPost;

            // Rebuild hash table from loaded post
            parseAndAddTags(newPost, i);
        }

        fscanf(file, "%d\n", &users[i].friendCount);
        for (int j = 0; j < users[i].friendCount; j++) {
            Friend* newFriend = malloc(sizeof(Friend));
            fscanf(file, "%d\n", &newFriend->friendIndex);
            newFriend->next = users[i].friends;
            users[i].friends = newFriend;
        }
    }

    fclose(file);
    printf("Successfully loaded %d user(s) from %s.\n", userCount, SAVE_FILE);
}

/**
 * @brief Frees all dynamically allocated memory from the hash table.
 */
void freeHashTable() {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        TagNode* current = tagHashTable[i];
        while (current != NULL) {
            // Free the list of post references
            PostRef* p = current->posts;
            while (p != NULL) {
                PostRef* tempP = p;
                p = p->next;
                free(tempP);
            }

            // Free the tag node itself
            TagNode* tempT = current;
            current = current->next;
            free(tempT);
        }
        tagHashTable[i] = NULL;
    }
}

/**
 * @brief Frees all dynamically allocated memory (posts, friends, hash table).
 */
void cleanup() {
    for (int i = 0; i < userCount; i++) {
        // Free all posts
        Post* p = users[i].posts;
        while (p != NULL) {
            Post* temp = p;
            p = p->next;
            free(temp);
        }
        users[i].posts = NULL;

        // Free all friends
        Friend* f = users[i].friends;
        while (f != NULL) {
            Friend* temp = f;
            f = f->next;
            free(temp);
        }
        users[i].friends = NULL;
    }

    // Free the hash table
    freeHashTable();
}
