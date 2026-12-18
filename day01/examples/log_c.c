#include <stdio.h>

int main(void)
{
    FILE *fp = fopen("vehicle_c.log", "w");

    if (fp == NULL)
    {
        perror("fopen");
        return 1;
    }

    if (fprintf(fp, "Low beam ON\nLeft signal ON\n") < 0)
    {
        perror("fprintf");
        fclose(fp);
        return 1;
    }

    if (fclose(fp) != 0)
    {
        perror("fclose");
        return 1;
    }

    printf("C log written\n");

    return 0;
}
