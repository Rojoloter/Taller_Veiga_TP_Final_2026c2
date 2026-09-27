echo 'crear none 2 tests' >> __client_0_pipe__
echo 'listar' >> __client_0_pipe__
sleep 10

echo 'listar' >> __client_1_pipe__
echo 'unirse none tests' >> __client_1_pipe__
echo 'listar' >> __client_1_pipe__

echo 'fin' >> __client_0_pipe__
echo 'fin' >> __client_1_pipe__
