#ifndef APPLICATION_INITIALIZE_H
#define APPLICATION_INITIALIZE_H

/* Initialize all application-level modules. */
void application_initialize(void);

/* Retry pending nonblocking startup commands. */
void application_service_pending_commands(void);

/* 1 ms control step using the last SCI command stored in parameters. */
void application_motor_control(void);

#endif /* APPLICATION_INITIALIZE_H */
