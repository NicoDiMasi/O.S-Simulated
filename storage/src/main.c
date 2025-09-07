#include <utils/hello.h>
#include <commons/log.h>

char *log_level_;
t_log* logger;

int main(int argc, char* argv[]) {
    saludar("storage");
    logger = log_create("master.log", "MASTER_LOGGER", 1, LOG_LEVEL_INFO);
    return 0;
}
